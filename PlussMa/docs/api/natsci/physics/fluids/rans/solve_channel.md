# `rans::solve_channel`

[Back to Reynolds-averaged turbulence models](../rans.md)

The mean flow of a fully developed turbulent channel.

## Signature

```cpp
rans::ChannelResult rans::solve_channel(const rans::ChannelOptions& options = {});
```

## What It Does

Solves the Reynolds-averaged equations for a turbulent channel flow between a wall and the centre plane, with one of two eddy-viscosity models, until the mean velocity stops changing. Lengths are scaled by the half height and velocities by the friction velocity, so the viscosity is {math}`1/Re_\tau` and the mean pressure gradient is 1. The exact answer for the total shear stress, {math}`(\nu + \nu_t)\,\mathrm dU/\mathrm dy = 1 - y`, and the logarithmic law of the wall {math}`U = \ln(y^+)/\kappa + B` are the checks.

`rans::ChannelOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `model` | `rans::Model` | `SpalartAllmaras` | The closure: `SpalartAllmaras` or `KOmegaSST`. |
| `friction_reynolds` | `double` | `1000` | {math}`Re_\tau = u_\tau h/\nu`; must exceed 1. A larger value gives a thinner wall layer. |
| `cells` | `std::int64_t` | `160` | The number of cells from the wall to the centre, at least 16. Raise it for a finer solution. |
| `stretching` | `double` | `3` | The clustering of cells at the wall; larger gives a finer first cell. |
| `max_iterations` | `std::int64_t` | `6000` | The most pseudo-time iterations. |
| `tolerance` | `double` | `1e-10` | The relative change of the velocity per iteration at which the run counts as converged. |
| `first_step` | `double` | `1e-6` | The smallest local pseudo-time step; must be positive. |
| `growth_limit` | `double` | `0.2` | Sets the local pseudo-time step relative to the shear; must be positive. |
| `max_step` | `double` | `20` | The largest pseudo-time step. |

`rans::ChannelResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `y` | `Series` | The cell centres, from the wall (0) to the centre plane (1). |
| `velocity` | `Series` | The mean velocity {math}`U` at the cell centres. |
| `eddy_viscosity` | `Series` | {math}`\nu_t` at the cell centres. |
| `total_stress` | `Series` | {math}`(\nu+\nu_t)\,\mathrm dU/\mathrm dy`; the exact answer is {math}`1-y`. |
| `k`, `omega`, `nu_tilde` | `Series` | The transported variables of the chosen model; those of the other model are undefined. |
| `converged` | `bool` | Whether the tolerance was reached. |
| `iterations` | `std::int64_t` | The iterations taken. |
| `residual` | `double` | The last relative change of the velocity. |

## Parameters

`options`
: The `rans::ChannelOptions` above; leave it out for Spalart-Allmaras at {math}`Re_\tau = 1000`.

## Returns

A `rans::ChannelResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::rans::`) when `cells` is below 16, `friction_reynolds` is not above 1, or `growth_limit` or `first_step` is not positive.

## Practical Examples

### Example 1

The default channel at {math}`Re_\tau = 1000`: the total stress follows the exact {math}`1 - y`, and the mean velocity at {math}`y = 0.2` ({math}`y^+ = 200`) lies on the logarithmic law {math}`\ln(y^+)/0.41 + B` with {math}`B` between 5 and 5.5.

<!-- example: natsci/reference/rans/solve_channel_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = rans::solve_channel();
  const auto weight = r.y.sub(0.2).abs();
  const auto at = weight.eq(weight.amin()).to(pluss::ScalarType::Float64);
  const auto stress_error = r.total_stress.sub(pluss::series::ones_like(r.y).sub(r.y)).abs().amax();
  out.writeln("converged =", r.converged, " iterations =", r.iterations);
  out.writeln("largest error of the total stress =", flat(stress_error)[0]);
  out.writeln("U at y = 0.2 :", flat(r.velocity.mul(at).sum())[0], " ln(200)/0.41 + 5.0 =", std::log(200.0) / 0.41 + 5.0, " centre velocity =", flat(r.velocity.amax())[0]);
}
```

Output

```text
converged = true  iterations = 2201
largest error of the total stress = 0.0017
U at y = 0.2 : 18.1981  ln(200)/0.41 + 5.0 = 17.9227  centre velocity = 22.1102
```
<!-- /example -->

### Example 2

The k-omega SST model on the same channel: the same exact stress balance, and a mean velocity of nearly the same form.

<!-- example: natsci/reference/rans/solve_channel_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  out.print_defaults(PrintOptions{}.fixed(4));
  rans::ChannelOptions options;
  options.model = rans::Model::KOmegaSST;
  const auto r = rans::solve_channel(options);
  const auto weight = r.y.sub(0.2).abs();
  const auto at = weight.eq(weight.amin()).to(pluss::ScalarType::Float64);
  const auto stress_error = r.total_stress.sub(pluss::series::ones_like(r.y).sub(r.y)).abs().amax();
  out.writeln("converged =", r.converged, " iterations =", r.iterations, " largest error of the total stress =", flat(stress_error)[0]);
  out.writeln("U at y = 0.2 :", flat(r.velocity.mul(at).sum())[0], " centre velocity =", flat(r.velocity.amax())[0]);
  out.writeln("k defined =", r.k.defined(), " omega defined =", r.omega.defined(), " nu_tilde defined =", r.nu_tilde.defined());
}
```

Output

```text
converged = true  iterations = 3115  largest error of the total stress = 0.0016
U at y = 0.2 : 18.3361  centre velocity = 21.7416
k defined = true  omega defined = true  nu_tilde defined = false
```
<!-- /example -->

### Example 3

Raising the Reynolds number thickens the logarithmic layer: the centre velocity at {math}`Re_\tau = 550, 1000, 2000` grows by 1.4 from 550 to 1000 and by 1.65 from 1000 to 2000, close to the {math}`\ln 2/0.41 = 1.7` that a doubling adds to the logarithmic law.

<!-- example: natsci/reference/rans/solve_channel_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  out.print_defaults(PrintOptions{}.fixed(3));
  for (const double re : {550.0, 1000.0, 2000.0}) {
    rans::ChannelOptions options;
    options.friction_reynolds = re;
    const auto r = rans::solve_channel(options);
    out.writeln("Re_tau =", re, " converged =", r.converged, " centre velocity =", flat(r.velocity.amax())[0]);
  }
}
```

Output

```text
Re_tau = 550.000  converged = true  centre velocity = 20.724
Re_tau = 1000.000  converged = true  centre velocity = 22.110
Re_tau = 2000.000  converged = true  centre velocity = 23.764
```
<!-- /example -->

### Example 4

A coarser mesh with fewer iterations: 64 cells, and the run reports honestly whether it converged.

<!-- example: natsci/reference/rans/solve_channel_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  out.print_defaults(PrintOptions{}.sci(4));
  rans::ChannelOptions options;
  options.cells = 64;
  options.max_iterations = 50;
  const auto r = rans::solve_channel(options);
  out.writeln("converged =", r.converged, " iterations =", r.iterations, " residual =", r.residual);
}
```

Output

```text
converged = false  iterations = 50  residual = 7.2035e-05
```
<!-- /example -->

### Example 5

A mesh with fewer than 16 cells is rejected.

<!-- example: natsci/reference/rans/solve_channel_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  rans::ChannelOptions options;
  options.cells = 8;
  try {
    rans::solve_channel(options);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::rans::solve_channel: needs cells >= 16, Re_tau > 1 and positive step limits
```
<!-- /example -->

## See Also

- [`rans::eddy_viscosity`](eddy_viscosity.md) evaluates a model on a flow state.
- [`rans::advance`](advance.md) steps a flow with a model.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="initial_transport.html">
    <span class="label">Next</span>
    <span class="title">initial_transport</span>
  </a>
</div>
<!-- apiref:nav:end -->
