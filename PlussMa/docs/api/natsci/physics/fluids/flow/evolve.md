# `fluids::evolve`

[Back to Incompressible flow](../flow.md)

A fixed number of time steps, with the whole trajectory.

## Signature

```cpp
fluids::FlowPath fluids::evolve(
    const fluids::IncompressibleState& initial,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    std::int64_t steps,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::FlowPath fluids::evolve(
    const fluids::IncompressibleState& initial,
    const spatial::PeriodicGrid& grid,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    std::int64_t steps,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::FlowPath fluids::evolve(
    const fluids::IncompressibleState& initial,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    std::int64_t steps,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::FlowPath fluids::evolve(
    const fluids::IncompressibleState& initial,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> step,
    std::int64_t steps,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {});
```

## What It Does

Takes `steps` steps of equal size from `start` and keeps the state after every one. Use it when you want the whole history, such as the kinetic energy against time.

`fluids::FlowPath` with fields:

| Field | Type | Meaning |
|---|---|---|
| `trajectory` | `common::Trajectory<common::Time>` | The times (`coordinate()`) and the states (`state()`, with `velocity` of shape `[steps + 1, ..., components, grid axes]` and `pressure`), the initial one first. |
| `steps` | `std::int64_t` | The number of steps taken. |
| `rate_evaluations` | `std::int64_t` | The total evaluations of the momentum equation. |
| `projections` | `std::int64_t` | The total projections. |

## Parameters

`initial`
: The state at `start`.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

`density`
: The fluid density, a `ScalarQuantity<fluids::Density>` that is positive, or a `SeriesQuantity<fluids::Density>` with one value per cell for a fluid whose density varies.

`viscosity`
: The kinematic viscosity as a `ScalarQuantity<fluids::KinematicViscosity>` (with a scalar density), or the dynamic viscosity as a `SeriesQuantity<fluids::DynamicViscosity>` with one value per cell (with a density field).

`start`
: The time of the initial state.

`step`
: The size of every step, positive.

`steps`
: The number of steps, zero or more; zero returns the initial state alone.

`options`
: The `fluids::StepOptions` of [`fluids::advance`](advance.md).

`body`
: A function `(time, state) -> SeriesQuantity<Acceleration>` giving a body force such as gravity or a driving pressure gradient; leave it empty for none.

## Returns

A `fluids::FlowPath`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the step is not positive, the number of steps is negative (message `natsci::solve::march: steps must be non-negative`) (zero steps return the initial state alone), or a step is refused.

## Practical Examples

### Example 1

The Taylor-Green vortex for 1 s in 50 steps: the kinetic energy at the start, the middle and the end against the exact {math}`0.25 e^{-4\nu t}`.

<!-- example: natsci/reference/flow/evolve_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto grid = periodic(32);
  const auto path = fluids::evolve(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(0.02), 50);
  const auto u = path.trajectory.state().get<common::Speed>("velocity").si_value();
  const auto energy = u.square().sum(1, false).mean({-2, -1}, false).mul(0.5);
  const auto times = path.trajectory.coordinate().si_value();
  out.writeln("velocity shape =", u.sizes(), " steps =", path.steps);
  for (const std::int64_t k : {0, 25, 50})
    out.writeln("t =", flat(times.select(0, k))[0], " energy =", flat(energy.select(0, k))[0], " exact =", 0.25 * std::exp(-0.4 * 0.02 * static_cast<double>(k)));
}
```

Output

```text
velocity shape = [51, 2, 32, 32]  steps = 50
t = 0.000000  energy = 0.250000  exact = 0.250000
t = 0.500000  energy = 0.204814  exact = 0.204683
t = 1.000000  energy = 0.167795  exact = 0.167580
```
<!-- /example -->

### Example 2

The cost: every step of the default rule evaluates the momentum equation and projects three times.

<!-- example: natsci/reference/flow/evolve_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto grid = periodic(16);
  const auto path = fluids::evolve(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(0.02), 10);
  out.writeln("steps =", path.steps, " rate evaluations =", path.rate_evaluations, " projections =", path.projections);
}
```

Output

```text
steps = 10  rate evaluations = 30  projections = 30
```
<!-- /example -->

### Example 3

A box grid: the channel history keeps the batch and field axes, with the time in front.

<!-- example: natsci/reference/flow/evolve_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto path = fluids::evolve(state, grid, bounds, density, viscosity, seconds(0.0), seconds(0.001), 3, {}, body);
  out.writeln("velocity shape =", path.trajectory.state().get<common::Speed>("velocity").si_value().sizes(), " steps =", path.steps);
}
```

Output

```text
velocity shape = [4, 2, 10, 16]  steps = 3
```
<!-- /example -->

### Example 4

A negative number of steps is rejected.

<!-- example: natsci/reference/flow/evolve_4.cpp -->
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
    fluids::evolve(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(0.01), -1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::solve::march: steps must be non-negative
```
<!-- /example -->

## See Also

- [`fluids::advance`](advance.md) is one step.
- [`fluids::evolve_to`](evolve_to.md) runs to a time.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="advance.html">
    <span class="label">Previous</span>
    <span class="title">advance</span>
  </a>
  <a class="next-link" href="evolve_to.html">
    <span class="label">Next</span>
    <span class="title">evolve_to</span>
  </a>
</div>
<!-- apiref:nav:end -->
