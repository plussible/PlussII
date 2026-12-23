# `fluids::settle`

[Back to Incompressible flow](../flow.md)

Time steps until the flow no longer changes.

## Signature

```cpp
fluids::SteadyResult fluids::settle(
    const fluids::IncompressibleState& initial,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    const fluids::SteadyOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::SteadyResult fluids::settle(
    const fluids::IncompressibleState& initial,
    const spatial::PeriodicGrid& grid,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    const fluids::SteadyOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::SteadyResult fluids::settle(
    const fluids::IncompressibleState& initial,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    const fluids::SteadyOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::SteadyResult fluids::settle(
    const fluids::IncompressibleState& initial,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    const fluids::SteadyOptions& options = {},
    const fluids::BodyFn& body = {});
```

## What It Does

Steps the flow with a fixed step and, every `check_interval` steps, measures how fast it is still changing (the largest acceleration, after projection). When the measure is below the tolerance on `required_checks` checks in a row, it stops: the flow has reached a steady state. Use it to find the steady flow of a forced channel or a cavity without choosing the end time.

`fluids::SteadyOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `max_steps` | `std::int64_t` | `10000` | The most steps taken. |
| `check_interval` | `std::int64_t` | `10` | The number of steps between checks. |
| `required_checks` | `std::int64_t` | `2` | The number of consecutive checks that must pass. Raise it to guard against a pause in a slow transient. |
| `absolute_tolerance` | `ScalarQuantity<Acceleration>` | `1e-8` | The acceleration below which the flow counts as steady. |
| `relative_tolerance` | `double` | `1e-6` | The tolerance as a fraction of the initial acceleration; the larger of the two is used. |
| `require_convergence` | `bool` | `true` | `true` raises an error when `max_steps` is reached first; `false` returns the last state with `converged` false. |
| `step` | `fluids::StepOptions` | defaults | The rule, form, guard and projection of each step. |

`fluids::SteadyResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `state` | `fluids::IncompressibleState` | The last state. |
| `residual` | `SeriesQuantity<Acceleration>` | The measure of change at the last check, per flow of the batch. |
| `converged` | `Series` | Whether each flow of the batch is steady. |
| `time` | `ScalarQuantity<Time>` | The time reached. |
| `steps` | `std::int64_t` | The steps taken. |
| `rate_evaluations` | `std::int64_t` | The evaluations of the momentum equation. |
| `projections` | `std::int64_t` | The projections. |

## Parameters

`initial`
: The state to start from.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

`density`
: The fluid density, a `ScalarQuantity<fluids::Density>` that is positive, or a `SeriesQuantity<fluids::Density>` with one value per cell for a fluid whose density varies.

`viscosity`
: The kinematic viscosity as a `ScalarQuantity<fluids::KinematicViscosity>` (with a scalar density), or the dynamic viscosity as a `SeriesQuantity<fluids::DynamicViscosity>` with one value per cell (with a density field).

`start`
: The initial time.

`step`
: The time step, positive and within the allowed step.

`options`
: The `fluids::SteadyOptions` above.

`body`
: A function `(time, state) -> SeriesQuantity<Acceleration>` giving a body force such as gravity or a driving pressure gradient; leave it empty for none.

## Returns

A `fluids::SteadyResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when an option is not positive (`max_steps`, `check_interval`, `required_checks`, `step`) or a tolerance is negative, or `max_steps` is reached with `require_convergence` set.

## Practical Examples

### Example 1

The channel at its equilibrium profile is already steady: two checks of one step pass at once, after two steps.

<!-- example: natsci/reference/flow/settle_1.cpp -->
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
  fluids::SteadyOptions options;
  options.check_interval = 1;
  options.absolute_tolerance = ScalarQuantity<common::Acceleration>::from_si(1e-9);
  options.step.rule = fluids::StepRule::Rk2;
  const auto r = fluids::settle(state, grid, bounds, density, viscosity, seconds(0.0), seconds(0.002), options, body);
  out.writeln("steps =", r.steps, " converged =", flat(r.converged.to(pluss::ScalarType::Float64)), " time =", r.time.si_value(), " residual =", flat(r.residual.si_value()));
}
```

Output

```text
steps = 2  converged = [1.000e+00]  time = 4.000e-03  residual = [0.000e+00]
```
<!-- /example -->

### Example 2

A budget that is too small, with the error switched off: the result reports that the flow is not yet steady.

<!-- example: natsci/reference/flow/settle_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  fluids::SteadyOptions options;
  options.max_steps = 1;
  options.check_interval = 1;
  options.required_checks = 2;
  options.require_convergence = false;
  options.absolute_tolerance = ScalarQuantity<common::Acceleration>::from_si(1e-9);
  const auto r = fluids::settle(state, grid, bounds, density, viscosity, seconds(0.0), seconds(0.002), options, body);
  out.writeln("steps =", r.steps, " converged =", flat(r.converged.to(pluss::ScalarType::Float64)));
}
```

Output

```text
steps = 1  converged = [0.000]
```
<!-- /example -->

### Example 3

The decaying Taylor-Green vortex is never steady in the absolute sense, but its acceleration decays as {math}`e^{-2\nu t}`, so it falls below the loose tolerance of 0.1 after about 3.4 s and the run stops there.

<!-- example: natsci/reference/flow/settle_3.cpp -->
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
  const auto grid = periodic(16);
  fluids::SteadyOptions options;
  options.check_interval = 5;
  options.absolute_tolerance = ScalarQuantity<common::Acceleration>::from_si(0.1);
  options.max_steps = 400;
  const auto r = fluids::settle(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(0.02), options);
  out.writeln("steps =", r.steps, " time =", r.time.si_value(), " residual =", flat(r.residual.si_value()));
}
```

Output

```text
steps = 170  time = 3.4000  residual = [0.0973]
```
<!-- /example -->

### Example 4

A step budget of zero is rejected.

<!-- example: natsci/reference/flow/settle_4.cpp -->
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
  fluids::SteadyOptions options;
  options.max_steps = 0;
  try {
    fluids::settle(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(0.01), options);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::settle: max_steps must be positive
```
<!-- /example -->

## See Also

- [`fluids::evolve_to`](evolve_to.md) runs for a given time.
- [`fluids::advance`](advance.md) is the step that is repeated.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="evolve_to.html">
    <span class="label">Previous</span>
    <span class="title">evolve_to</span>
  </a>
</div>
<!-- apiref:nav:end -->
