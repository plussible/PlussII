# `fluids::evolve_to`

[Back to Incompressible flow](../flow.md)

Time steps up to a stop time, with the step chosen by the stability limit.

## Signature

```cpp
fluids::FlowPath fluids::evolve_to(
    const fluids::IncompressibleState& initial,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const fluids::RunOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::FlowPath fluids::evolve_to(
    const fluids::IncompressibleState& initial,
    const spatial::PeriodicGrid& grid,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const fluids::RunOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::FlowPath fluids::evolve_to(
    const fluids::IncompressibleState& initial,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const fluids::RunOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::FlowPath fluids::evolve_to(
    const fluids::IncompressibleState& initial,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const fluids::RunOptions& options = {},
    const fluids::BodyFn& body = {});
```

## What It Does

Marches from `start` to `stop`, choosing each step as a fraction of the allowed step of [`fluids::step_limit`](step_limit.md) and shortening the last one to land on `stop`. Use it when you know how long to run and not how many steps that takes. Returns the same `fluids::FlowPath` as [`fluids::evolve`](evolve.md).

`fluids::RunOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `safety` | `double` | `0.9` | The fraction of the allowed step that is taken, in (0, 1]. Lower it to take smaller steps. |
| `min_step` | `ScalarQuantity<Time>` | 0 | The smallest step; a step below it is raised to it. |
| `max_step` | `ScalarQuantity<Time>` | infinity | The largest step; set it to resolve a fast body force. |
| `max_steps` | `std::int64_t` | `100000` | The most steps taken; reaching it before `stop` is an error. |
| `step` | `fluids::StepOptions` | defaults | The rule, form, guard and projection of each step, see [`fluids::advance`](advance.md). |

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
: The initial time.

`stop`
: The time to reach, after `start`.

`options`
: The `fluids::RunOptions` above.

`body`
: A function `(time, state) -> SeriesQuantity<Acceleration>` giving a body force such as gravity or a driving pressure gradient; leave it empty for none.

## Returns

A `fluids::FlowPath` whose last time is `stop`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::` or, for the time bounds, `natsci::solve::`) when `stop` is not after `start`, the options are invalid, or `max_steps` is reached first.

## Practical Examples

### Example 1

The Taylor-Green vortex to 1 s: the number of steps the limit led to, and the energy at the end against {math}`0.25 e^{-0.4}`.

<!-- example: natsci/reference/flow/evolve_to_1.cpp -->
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
  const auto path = fluids::evolve_to(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(1.0));
  const auto u = path.trajectory.state().get<common::Speed>("velocity").si_value();
  const auto last = u.select(0, u.size(0) - 1);
  const auto energy = last.square().sum(0, false).mean().mul(0.5);
  out.writeln("steps =", path.steps, " last time =", flat(path.trajectory.coordinate().si_value().select(0, u.size(0) - 1))[0]);
  out.writeln("energy =", flat(energy)[0], " exact =", 0.25 * std::exp(-0.4));
}
```

Output

```text
steps = 21  last time = 1.000000
energy = 0.167795  exact = 0.167580
```
<!-- /example -->

### Example 2

A lower safety factor takes more steps to the same time.

<!-- example: natsci/reference/flow/evolve_to_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto grid = periodic(32);
  for (const double safety : {0.9, 0.45}) {
    fluids::RunOptions options;
    options.safety = safety;
    const auto path = fluids::evolve_to(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(0.5), options);
    out.writeln("safety =", safety, " steps =", path.steps);
  }
}
```

Output

```text
safety = 0.90  steps = 11
safety = 0.45  steps = 22
```
<!-- /example -->

### Example 3

A cap on the step: `max_step` of 0.01 forces at least 50 steps to reach 0.5 s.

<!-- example: natsci/reference/flow/evolve_to_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto grid = periodic(32);
  fluids::RunOptions options;
  options.max_step = seconds(0.01);
  const auto path = fluids::evolve_to(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(0.0), seconds(0.5), options);
  out.writeln("steps =", path.steps);
}
```

Output

```text
steps = 50
```
<!-- /example -->

### Example 4

A stop time that is not after the start is rejected.

<!-- example: natsci/reference/flow/evolve_to_4.cpp -->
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
    fluids::evolve_to(start(grid, 0.1, 0.0), grid, density, viscosity, seconds(1.0), seconds(0.5));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::solve::march_to: stop must be finite and greater than start
```
<!-- /example -->

## See Also

- [`fluids::evolve`](evolve.md) takes a fixed number of steps.
- [`fluids::settle`](settle.md) runs until the flow stops changing.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="evolve.html">
    <span class="label">Previous</span>
    <span class="title">evolve</span>
  </a>
  <a class="next-link" href="settle.html">
    <span class="label">Next</span>
    <span class="title">settle</span>
  </a>
</div>
<!-- apiref:nav:end -->
