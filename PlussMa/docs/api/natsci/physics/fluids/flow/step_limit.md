# `fluids::step_limit`

[Back to Incompressible flow](../flow.md)

The largest time step that keeps a step stable.

## Signature

```cpp
fluids::StepLimits fluids::step_limit(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const fluids::StepGuard& guard = {});

fluids::StepLimits fluids::step_limit(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const fluids::StepGuard& guard = {});

fluids::StepLimits fluids::step_limit(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    const fluids::StepGuard& guard = {});

fluids::StepLimits fluids::step_limit(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    const fluids::StepGuard& guard = {});
```

## What It Does

The largest step an explicit step can take on this state: the convection limit, from how far the fluid travels across one cell, and the diffusion limit, from how fast viscosity spreads across one cell, each scaled by a safety factor. [`fluids::advance`](advance.md) checks the step against it; call it to choose a step.

`fluids::StepLimits` with fields:

| Field | Type | Meaning |
|---|---|---|
| `convection` | `SeriesQuantity<Time>` | The convection limit, per flow of the batch. |
| `diffusion` | `SeriesQuantity<Time>` | The diffusion limit. |
| `allowed` | `SeriesQuantity<Time>` | The smaller of the two. |

`fluids::StepGuard` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `courant` | `double` | `0.5` | The fraction of the convection limit that is allowed. Lower it for a safer step. |
| `diffusion` | `double` | `0.5` | The fraction of the diffusion limit that is allowed. |
| `enforce` | `bool` | `true` | `true` makes [`fluids::advance`](advance.md) refuse a step above the allowed one; `false` accepts any step. |

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`viscosity`
: The kinematic viscosity as a `ScalarQuantity<fluids::KinematicViscosity>` (with a scalar density), or the dynamic viscosity as a `SeriesQuantity<fluids::DynamicViscosity>` with one value per cell (with a density field).

`density`
: The density field, with a dynamic viscosity field.

`guard`
: The `fluids::StepGuard` above.

## Returns

A `fluids::StepLimits`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the viscosity is negative, a guard factor is not positive, or the fields do not match the grid.

## Practical Examples

### Example 1

The Taylor-Green vortex on a 32 by 32 grid: the three limits.

<!-- example: natsci/reference/flow/step_limit_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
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
  const auto grid = periodic(32);
  const auto lim = fluids::step_limit(start(grid, 0.1, 0.0), grid, viscosity);
  out.writeln("convection =", flat(lim.convection.si_value()), " diffusion =", flat(lim.diffusion.si_value()), " allowed =", flat(lim.allowed.si_value()));
  out.writeln("grid spacing =", grid.spacing(0).si_value(), " (the fluid goes 1 per second)");
}
```

Output

```text
convection = [0.0496]  diffusion = [0.0964]  allowed = [0.0496]
grid spacing = 0.1963  (the fluid goes 1 per second)
```
<!-- /example -->

### Example 2

Halving the grid spacing halves the convection limit and quarters the diffusion limit.

<!-- example: natsci/reference/flow/step_limit_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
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
  for (std::int64_t n : {16, 32, 64}) {
    const auto grid = periodic(n);
    const auto lim = fluids::step_limit(start(grid, 0.1, 0.0), grid, viscosity);
    out.writeln("n =", n, " convection =", flat(lim.convection.si_value()), " diffusion =", flat(lim.diffusion.si_value()));
  }
}
```

Output

```text
n = 16  convection = [0.10206]  diffusion = [0.38553]
n = 32  convection = [0.04956]  diffusion = [0.09638]
n = 64  convection = [0.02460]  diffusion = [0.02410]
```
<!-- /example -->

### Example 3

The guard factors scale the limits: a courant factor of 0.25 instead of 0.5 halves the convection limit.

<!-- example: natsci/reference/flow/step_limit_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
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
  fluids::StepGuard guard;
  guard.courant = 0.25;
  const auto a = fluids::step_limit(start(grid, 0.1, 0.0), grid, viscosity);
  const auto b = fluids::step_limit(start(grid, 0.1, 0.0), grid, viscosity, guard);
  out.writeln("default =", flat(a.convection.si_value()), " courant 0.25 =", flat(b.convection.si_value()));
}
```

Output

```text
default = [0.04956]  courant 0.25 = [0.02478]
```
<!-- /example -->

### Example 4

A negative viscosity is rejected.

<!-- example: natsci/reference/flow/step_limit_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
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
  try {
    fluids::step_limit(start(grid, 0.1, 0.0), grid, ScalarQuantity<fluids::KinematicViscosity>::from_si(-0.1));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::step_limit: viscosity must be finite and non-negative
```
<!-- /example -->

## See Also

- [`fluids::advance`](advance.md) enforces the limit.
- [`fluids::evolve_to`](evolve_to.md) chooses the steps itself.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="project.html">
    <span class="label">Previous</span>
    <span class="title">project</span>
  </a>
  <a class="next-link" href="advance.html">
    <span class="label">Next</span>
    <span class="title">advance</span>
  </a>
</div>
<!-- apiref:nav:end -->
