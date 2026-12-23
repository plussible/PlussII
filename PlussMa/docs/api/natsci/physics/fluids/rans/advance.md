# `rans::advance`

[Back to Reynolds-averaged turbulence models](../rans.md)

One time step of a flow with a Reynolds-averaged closure.

## Signature

```cpp
rans::CoupledStep rans::advance(
    const fluids::IncompressibleState& state,
    const rans::Transport& transport,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const rans::Closure& closure,
    common::ScalarQuantity<common::Time> time,
    common::ScalarQuantity<common::Time> step,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {});

rans::CoupledStep rans::advance(
    const fluids::IncompressibleState& state,
    const rans::Transport& transport,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const rans::Closure& closure,
    common::ScalarQuantity<common::Time> time,
    common::ScalarQuantity<common::Time> step,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {},
    const pluss::Series& wall_distance = pluss::series::undefined());
```

## What It Does

One step of a flow with the model coupled to it: the transported variables are advanced by the step, the eddy viscosity follows from them, and the flow takes a step of [`fluids::advance`](../flow/advance.md) with the viscosity {math}`\nu + \nu_t`. Keep the returned transport for the next step.

`rans::CoupledStep` with fields:

| Field | Type | Meaning |
|---|---|---|
| `flow` | `fluids::StepResult` | The result of the flow step. |
| `transport` | `rans::Transport` | The updated variables of the model. |

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`transport`
: The `rans::Transport` carrying the variables of the closure, from [`rans::initial_transport`](initial_transport.md) or a previous step. It has the fields `nu_tilde` (Spalart-Allmaras) and `k` and `omega` (SST), each a `pluss::Series` of the shape of the pressure.

`grid`, `bounds`
: A `spatial::BoxGrid` with its `fluids::FlowBounds`, or a `spatial::PeriodicGrid`.

`density`, `viscosity`
: The density and the molecular kinematic viscosity.

`closure`
: `rans::Closure` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `model` | `rans::Model` | `SpalartAllmaras` | `SpalartAllmaras` carries one variable, the modified viscosity {math}`\tilde\nu`; `KOmegaSST` carries the turbulent kinetic energy `k` and the specific dissipation `omega`. |
| `freestream` | `double` | `3` | The starting level away from walls, as a multiple of the molecular viscosity: {math}`\tilde\nu/\nu` for Spalart-Allmaras and {math}`\nu_t/\nu` for SST. |

`time`, `step`, `options`, `body`
: As in [`fluids::advance`](../flow/advance.md). The `Imex1` rule is not available.

`wall_distance`
: On a periodic grid, the distance of every cell to a wall, for the source and destruction terms of the model; leave it undefined for a flow without walls. A box grid takes the distance from its walls.

## Returns

A `rans::CoupledStep`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::rans::`) when the rule is `Imex1`, the transport lacks the variables of the closure, or the flow step is refused.

## Practical Examples

### Example 1

Ten steps of the channel with Spalart-Allmaras: the viscosity variable stays positive and the discrete Poiseuille equilibrium is disturbed only by the added eddy viscosity.

<!-- example: natsci/reference/rans/advance_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  fluids::StepOptions options;
  options.projection.poisson.solve.max_iterations = 800;
  options.projection.poisson.solve.absolute_tolerance = 1e-12;
  options.projection.poisson.solve.relative_tolerance = 1e-12;
  options.projection.poisson.solve.check_interval = 1;
  options.projection.poisson.mean_tolerance = 1e-12;
  const rans::Closure closure;
  auto flow = state;
  auto transport = rans::initial_transport(closure, viscosity, state);
  for (int k = 0; k < 10; ++k) {
    const auto r = rans::advance(flow, transport, grid, bounds, density, viscosity, closure, seconds(0.001 * k), seconds(0.001), options, body);
    flow = r.flow.state;
    transport = r.transport;
  }
  out.writeln("nu_tilde range =", flat(transport.nu_tilde.amin())[0], flat(transport.nu_tilde.amax())[0], " start =", 3.0 * nu);
  out.writeln("largest velocity change =", flat(flow.velocity().si_value().sub(state.velocity().si_value()).abs().amax())[0]);
}
```

Output

```text
nu_tilde range = 3.74087e-02 4.80778e-01  start = 6.00000e-01
largest velocity change = 9.86790e-04
```
<!-- /example -->

### Example 2

The SST model on the same channel: both variables are carried, and the step returns them.

<!-- example: natsci/reference/rans/advance_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  rans::Closure closure;
  closure.model = rans::Model::KOmegaSST;
  const auto t0 = rans::initial_transport(closure, viscosity, state);
  const auto r = rans::advance(state, t0, grid, bounds, density, viscosity, closure, seconds(0.0), seconds(0.001), {}, body);
  out.writeln("k:", flat(t0.k.amax())[0], "->", flat(r.transport.k.amax())[0], "  omega:", flat(t0.omega.amax())[0], "->", flat(r.transport.omega.amax())[0]);
  out.writeln("divergence after the step =", flat(r.flow.divergence.max_abs.si_value()));
}
```

Output

```text
k: 6.00000 -> 5.99574   omega: 10.00000 -> 37903.62699
divergence after the step = [0.00000]
```
<!-- /example -->

### Example 3

A periodic box with an assumed distance to a wall of 1 everywhere: the transport variable is advected and produced at the strain of the vortex.

<!-- example: natsci/reference/rans/advance_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto grid = periodic(16);
  const auto st = start(grid, 0.1, 0.0);
  const rans::Closure closure;
  const auto t0 = rans::initial_transport(closure, viscosity, st);
  const auto distance = pluss::series::ones({16, 16}, pluss::ScalarType::Float64);
  const auto r = rans::advance(st, t0, grid, density, viscosity, closure, seconds(0.0), seconds(0.01), {}, {}, distance);
  out.writeln("nu_tilde range after one step =", flat(r.transport.nu_tilde.amin())[0], flat(r.transport.nu_tilde.amax())[0], " start =", 0.3);
}
```

Output

```text
nu_tilde range after one step = 0.29428 0.29449  start = 0.30000
```
<!-- /example -->

### Example 4

The implicit rule cannot be combined with a closure.

<!-- example: natsci/reference/rans/advance_4.cpp -->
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
  const rans::Closure closure;
  const auto t0 = rans::initial_transport(closure, viscosity, state);
  fluids::StepOptions options;
  options.rule = fluids::StepRule::Imex1;
  try {
    rans::advance(state, t0, grid, bounds, density, viscosity, closure, seconds(0.0), seconds(0.001), options, body);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::rans::advance: Imex1 needs scalar viscosity; use an explicit rule with a closure
```
<!-- /example -->

## See Also

- [`rans::initial_transport`](initial_transport.md) makes the first transport.
- [`rans::eddy_viscosity`](eddy_viscosity.md) evaluates the model alone.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eddy_viscosity.html">
    <span class="label">Previous</span>
    <span class="title">eddy_viscosity</span>
  </a>
</div>
<!-- apiref:nav:end -->
