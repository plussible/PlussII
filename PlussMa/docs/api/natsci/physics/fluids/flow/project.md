# `fluids::project`

[Back to Incompressible flow](../flow.md)

Removes the divergence from a velocity field.

## Signature

```cpp
fluids::ProjectionResult fluids::project(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<common::Time>& step,
    const fluids::ProjectionOptions& options = {});

fluids::ProjectionResult fluids::project(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::ScalarQuantity<common::Time>& step,
    const fluids::ProjectionOptions& options = {});

fluids::ProjectionResult fluids::project(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<common::Time>& step,
    const fluids::ProjectionOptions& options = {});

fluids::ProjectionResult fluids::project(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::ScalarQuantity<common::Time>& step,
    const fluids::ProjectionOptions& options = {});
```

## What It Does

Makes the velocity divergence-free, which an incompressible flow must be. It solves a Poisson equation for a pressure correction {math}`\delta p` and subtracts its gradient, {math}`\mathbf u \leftarrow \mathbf u - (\Delta t/\rho)\nabla\delta p`, and adds the correction to the pressure. A time step calls it for you; call it directly to clean up a field that you build or load, such as an initial condition.

`fluids::ProjectionResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `state` | `fluids::IncompressibleState` | The projected velocity and the corrected pressure. |
| `pressure_correction` | `SeriesQuantity<Pressure>` | The correction {math}`\delta p` that was applied. |
| `before` | `fluids::DivergenceReport` | The divergence before the projection. |
| `after` | `fluids::DivergenceReport` | The divergence after it. |
| `residual_norm` | `Series` | The residual norm of the Poisson solve, per flow of the batch. |
| `relative_residual` | `Series` | The residual relative to the right-hand side. |
| `converged` | `Series` | Whether each solve reached its tolerance. |
| `breakdown` | `Series` | Whether each solve stopped for a numerical reason. |
| `iterations` | `std::int64_t` | The number of conjugate-gradient iterations. |

`fluids::ProjectionOptions` with the field:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `poisson` | `common::PoissonOptions` | defaults | The solver of the Poisson equation: `stencil` (the compact or wide discrete Laplacian, with `Compact` by default; the wide one matches the centred divergence exactly on a periodic grid), `method` (`Auto` chooses the solver), `pc` (the preconditioner, `Diag` by default), `solve` (the conjugate-gradient settings: `max_iterations`, `absolute_tolerance`, `relative_tolerance`, `check_interval`), `mean_tolerance` (the allowed mean of the right-hand side, 1e-10) and `require_convergence` (`true` raises an error if a solve does not converge). Tighten `solve` for an accurate projection.

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

`density`
: The fluid density, positive; a field for a variable-density fluid.

`step`
: The time step {math}`\Delta t` that the correction is scaled for, positive. It sets the size of the pressure correction and not the projected velocity.

`options`
: The `fluids::ProjectionOptions` above.

## Returns

A `fluids::ProjectionResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the density or the step is not positive, the state does not match the grid, a solve does not converge while `require_convergence` is set, or the fluxes through the boundary of a closed box do not balance.

## Practical Examples

### Example 1

A field with a divergence: the vortex plus the gradient of {math}`\sin x \sin y` has the divergence {math}`-2\sin x\sin y`. After projection it is at the level of the solver tolerance.

<!-- example: natsci/reference/flow/project_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = periodic(32);
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  const auto bump = x.cos().mul(y.sin()).unsqueeze(0).unite(std::vector<pluss::Series>{x.sin().mul(y.cos()).unsqueeze(0)}, 0);
  const auto u = vortex(grid, 0.1, 0.0);
  const auto st = fluids::make_state(speed(u.add(bump.mul(0.3))), pressure(u.select(0, 0).mul(0.0)), grid);
  fluids::ProjectionOptions options;
  options.poisson.solve.absolute_tolerance = 1e-12;
  options.poisson.solve.relative_tolerance = 1e-12;
  options.poisson.solve.max_iterations = 400;
  const auto r = fluids::project(st, grid, density, seconds(0.1), options);
  out.writeln("divergence before =", flat(r.before.max_abs.si_value()), " after =", flat(r.after.max_abs.si_value()), " converged =", flat(r.converged.to(pluss::ScalarType::Float64)));
}
```

Output

```text
divergence before = [5.904e-01]  after = [3.331e-15]  converged = [1.000e+00]
```
<!-- /example -->

### Example 2

A field that is already divergence-free is left as it was: the pressure correction vanishes.

<!-- example: natsci/reference/flow/project_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = periodic(32);
  const auto st = start(grid, 0.1, 0.0);
  fluids::ProjectionOptions options;
  options.poisson.solve.absolute_tolerance = 1e-12;
  options.poisson.solve.relative_tolerance = 1e-12;
  options.poisson.solve.max_iterations = 400;
  const auto r = fluids::project(st, grid, density, seconds(0.1), options);
  out.writeln("largest change of the velocity =", flat(r.state.velocity().si_value().sub(st.velocity().si_value()).abs().amax())[0], " largest correction =", flat(r.pressure_correction.si_value().abs().amax())[0]);
}
```

Output

```text
largest change of the velocity = 3.331e-16  largest correction = 1.551e-15
```
<!-- /example -->

### Example 3

A closed box with walls on every side: the projection leaves no divergence in any cell, including those at the walls.

<!-- example: natsci/reference/flow/project_3.cpp -->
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
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  // a channel 1 long and 1 high with walls at the bottom and the top, driven by a steady body acceleration g; the discrete equilibrium is a parabola in y
  const std::int64_t nx = 10, ny = 16;
  const double nu = 0.2, g = 0.8, hy = 1.0 / ny, mid = 0.5 * (ny - 1), curve = hy * hy / (2.0 * nu);
  const double peak = 0.5 * curve * ((mid + 1.0) * (mid + 1.0) + mid * mid);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(nu);
  const auto grid = spatial::make_box_grid({nx, ny}, {ScalarQuantity<common::Length>::from_si(1.0 / nx), ScalarQuantity<common::Length>::from_si(hy)});
  const auto j = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64);
  const auto profile = j.sub(mid).square().mul(-curve).add(peak).mul(g);
  const auto ux = profile.reshape({1, ny}).expand({nx, ny}, true);
  const auto velocity = pair(ux, pluss::series::zeros_like(ux));
  const auto state = fluids::make_state(SeriesQuantity<common::Speed>::from_si(velocity), SeriesQuantity<common::Pressure>::from_si(pluss::series::zeros_like(ux)), grid);
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet({0, spatial::Side::Low}, SeriesQuantity<common::Speed>::from_si(pair(profile, pluss::series::zeros_like(profile)))),
                                                 fluids::outlet({0, spatial::Side::High}),
                                                 fluids::no_slip({1, spatial::Side::Low}),
                                                 fluids::no_slip({1, spatial::Side::High})});
  const auto push = pair(pluss::series::full_like(ux, g), pluss::series::zeros_like(ux));
  const fluids::BodyFn body = [push](ScalarQuantity<common::Time>, const fluids::IncompressibleState &) { return SeriesQuantity<common::Acceleration>::from_si(push); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto closed = spatial::make_box_grid({8, 12}, {ScalarQuantity<common::Length>::from_si(1.0 / 8), ScalarQuantity<common::Length>::from_si(1.0 / 12)});
  const auto walls = fluids::flow_bounds(closed, {fluids::no_slip({0, spatial::Side::Low}), fluids::no_slip({0, spatial::Side::High}), fluids::no_slip({1, spatial::Side::Low}), fluids::no_slip({1, spatial::Side::High})});
  const auto x = pluss::series::arange(0, 8, 1, pluss::ScalarType::Float64).add(0.5).div(8.0).reshape({8, 1}).expand({8, 12}, true);
  const auto y = pluss::series::arange(0, 12, 1, pluss::ScalarType::Float64).add(0.5).div(12.0).reshape({1, 12}).expand({8, 12}, true);
  const auto u = pair(x.mul(y), x.square().sub(y));
  const auto st = fluids::make_state(SeriesQuantity<common::Speed>::from_si(u), SeriesQuantity<common::Pressure>::from_si(pluss::series::zeros({8, 12}, pluss::ScalarType::Float64)), closed);
  fluids::ProjectionOptions options;
  options.poisson.solve.max_iterations = 800;
  options.poisson.solve.absolute_tolerance = 1e-12;
  options.poisson.solve.relative_tolerance = 1e-12;
  options.poisson.solve.check_interval = 1;
  options.poisson.mean_tolerance = 1e-12;
  const auto r = fluids::project(st, closed, walls, density, seconds(0.1), options);
  out.writeln("divergence before =", flat(r.before.max_abs.si_value()), " after =", flat(r.after.max_abs.si_value()), " converged =", flat(r.converged.to(pluss::ScalarType::Float64)));
}
```

Output

```text
divergence before = [1.191e+01]  after = [7.017e-14]  converged = [1.000e+00]
```
<!-- /example -->

### Example 4

A step that is not positive is rejected.

<!-- example: natsci/reference/flow/project_4.cpp -->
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
    fluids::project(start(grid, 0.1, 0.0), grid, density, seconds(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::project: step must be finite and positive
```
<!-- /example -->

## See Also

- [`fluids::div_report`](div_report.md) measures the divergence.
- [`fluids::advance`](advance.md) projects after every stage.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mom_rate.html">
    <span class="label">Previous</span>
    <span class="title">mom_rate</span>
  </a>
  <a class="next-link" href="step_limit.html">
    <span class="label">Next</span>
    <span class="title">step_limit</span>
  </a>
</div>
<!-- apiref:nav:end -->
