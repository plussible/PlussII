# `les::sgs_dissipation`

[Back to Large-eddy simulation](../les.md)

The mean energy that the eddy viscosity removes.

## Signature

```cpp
pluss::Series les::sgs_dissipation(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const les::Closure& closure = {});
```

## What It Does

The mean over the grid of the subgrid dissipation {math}`\langle 2\nu_t S_{ij}S_{ij}\rangle`: the rate, in m squared per s cubed, at which the model drains kinetic energy from the resolved flow. Add it to the molecular dissipation of [`fluids::flow_stats`](../flow/flow_stats.md) for the total, or compare it across closures.

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`grid`
: A `spatial::PeriodicGrid`.

`closure`
: `les::Closure` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `model` | `les::Model` | `Wale` | `Smagorinsky` is {math}`\nu_t = (C_s\Delta)^2|S|` with {math}`|S| = \sqrt{2S_{ij}S_{ij}}`; it is simple but does not vanish in pure shear or at a wall. `Wale` is zero in pure shear and falls as the cube of the distance from a wall, so it needs no damping function. `DynamicSmagorinsky` finds the constant from the resolved field itself (periodic grids only). |
| `constant` | `double` | negative | The constant {math}`C_s` (0.17 when negative) or {math}`C_w` (0.325 when negative). The dynamic model ignores it. |
| `width` | `double` | `0` | The filter width {math}`\Delta` in metres; zero takes the geometric mean of the grid spacings. |
| `clip` | `bool` | `true` | Dynamic model: keeps the constant from going negative, which would feed energy back to the resolved flow. |
| `local_average` | `bool` | `false` | Dynamic model: filters the numerator and denominator locally instead of averaging them over the whole field. |
| `test_ratio` | `double` | {math}`\sqrt6` | Dynamic model: the width of the test filter as a multiple of {math}`\Delta`; it must exceed 1. |

## Returns

A `pluss::Series` with one value per flow of the batch (a rank-0 series for a single flow).

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::les::`) when the closure is invalid.

## Practical Examples

### Example 1

Smagorinsky on the Taylor-Green vortex: the mean of {math}`(C_s\Delta)^2|S|^3` with {math}`|S| = 2|\sin x\sin y|` is {math}`8(C_s\Delta)^2(4/3\pi)^2`; the grid value is within 2% of it.

<!-- example: natsci/reference/les/sgs_dissipation_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace les = pluss::subsp::natsci::physics::fluids::les;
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto grid = periodic(32);
  les::Closure closure;
  closure.model = les::Model::Smagorinsky;
  const double delta = two_pi / 32.0;
  const double exact = 8.0 * std::pow(0.17 * delta, 2) * std::pow(4.0 / (3.0 * std::numbers::pi), 2);
  out.writeln("dissipation =", flat(les::sgs_dissipation(start(grid, 0.1, 0.0), grid, closure)), " formula =", exact);
}
```

Output

```text
dissipation = [0.001575]  formula = 0.001606
```
<!-- /example -->

### Example 2

A batch of two vortices, the second at half the amplitude: the dissipation goes as the cube of the amplitude, so the first is eight times the second.

<!-- example: natsci/reference/les/sgs_dissipation_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace les = pluss::subsp::natsci::physics::fluids::les;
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto grid = periodic(32);
  const auto u = vortex(grid, 0.1, 0.0);
  const auto both = u.unsqueeze(0).unite(std::vector<pluss::Series>{u.mul(0.5).unsqueeze(0)}, 0);
  const auto st = fluids::make_state(speed(both), pressure(pluss::series::zeros({2, 32, 32}, pluss::ScalarType::Float64)), grid);
  les::Closure closure;
  closure.model = les::Model::Smagorinsky;
  const auto d = flat(les::sgs_dissipation(st, grid, closure));
  out.writeln("dissipation =", d, " ratio =", d[0] / d[1]);
}
```

Output

```text
dissipation = [0.00157, 0.00020]  ratio = 8.00000
```
<!-- /example -->

### Example 3

The default model, WALE, on the same vortex, against Smagorinsky: WALE responds to a different part of the velocity gradient and gives about a twentieth of the Smagorinsky value here.

<!-- example: natsci/reference/les/sgs_dissipation_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace les = pluss::subsp::natsci::physics::fluids::les;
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto grid = periodic(32);
  les::Closure smag;
  smag.model = les::Model::Smagorinsky;
  const auto st = start(grid, 0.1, 0.0);
  out.writeln("WALE =", flat(les::sgs_dissipation(st, grid)), " Smagorinsky =", flat(les::sgs_dissipation(st, grid, smag)));
}
```

Output

```text
WALE = [0.000086]  Smagorinsky = [0.001575]
```
<!-- /example -->

### Example 4

A closure with a negative width is rejected.

<!-- example: natsci/reference/les/sgs_dissipation_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace les = pluss::subsp::natsci::physics::fluids::les;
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
  const auto grid = periodic(8);
  les::Closure closure;
  closure.width = -1.0;
  try {
    les::sgs_dissipation(start(grid, 0.1, 0.0), grid, closure);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::les: closure constant, width and test ratio must be finite (width >= 0, ratio > 1)
```
<!-- /example -->

## See Also

- [`les::eddy_viscosity`](eddy_viscosity.md) is the viscosity that is averaged.
- [`fluids::flow_stats`](../flow/flow_stats.md) gives the molecular dissipation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eddy_viscosity.html">
    <span class="label">Previous</span>
    <span class="title">eddy_viscosity</span>
  </a>
  <a class="next-link" href="advance.html">
    <span class="label">Next</span>
    <span class="title">advance</span>
  </a>
</div>
<!-- apiref:nav:end -->
