# `les::advance`

[Back to Large-eddy simulation](../les.md)

One time step of a flow with a large-eddy closure.

## Signature

```cpp
fluids::StepResult les::advance(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const les::Closure& closure,
    common::ScalarQuantity<common::Time> time,
    common::ScalarQuantity<common::Time> step,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {});

fluids::StepResult les::advance(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const les::Closure& closure,
    common::ScalarQuantity<common::Time> time,
    common::ScalarQuantity<common::Time> step,
    const fluids::StepOptions& options = {},
    const fluids::BodyFn& body = {});
```

## What It Does

A step of [`fluids::advance`](../flow/advance.md) in which the viscosity is {math}`\nu + \nu_t`, with the eddy viscosity found again from the state at every stage of the step. It returns the same `fluids::StepResult`. The stability limit of the step uses the larger viscosity.

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`grid`
: A `spatial::PeriodicGrid` or, with `bounds`, a `spatial::BoxGrid`.

`bounds`
: The `fluids::FlowBounds` of a box grid; not used with a periodic grid.

`density`
: The fluid density, positive.

`viscosity`
: The molecular kinematic viscosity, not negative.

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

`time`, `step`, `options`, `body`
: As in [`fluids::advance`](../flow/advance.md). The `Imex1` rule is not available with a closure.

## Returns

A `fluids::StepResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::les::`) when the rule is `Imex1`, the closure is invalid, or the step is refused (see [`fluids::advance`](../flow/advance.md)).

## Practical Examples

### Example 1

Smagorinsky on the Taylor-Green vortex for 0.5 s in 20 steps: the closure removes energy faster than the molecular viscosity alone.

<!-- example: natsci/reference/les/advance_1.cpp -->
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
  auto plain = start(grid, 0.1, 0.0), modelled = plain;
  for (int k = 0; k < 20; ++k) {
    plain = fluids::advance(plain, grid, density, viscosity, seconds(0.025 * k), seconds(0.025)).state;
    modelled = les::advance(modelled, grid, density, viscosity, closure, seconds(0.025 * k), seconds(0.025)).state;
  }
  const auto e = [&](const fluids::IncompressibleState &s) { return flat(fluids::flow_stats(s.velocity(), grid, density, viscosity).kinetic_mean.si_value())[0]; };
  out.writeln("energy with molecular viscosity =", e(plain), " with the closure =", e(modelled), " molecular exact =", 0.25 * std::exp(-0.4 * 0.5));
}
```

Output

```text
energy with molecular viscosity = 0.204814  with the closure = 0.204593  molecular exact = 0.204683
```
<!-- /example -->

### Example 2

A box grid: the channel profile is pure shear, so WALE adds no viscosity and keeps the equilibrium, while Smagorinsky thickens the profile and it changes.

<!-- example: natsci/reference/les/advance_2.cpp -->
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
  fluids::StepOptions options;
  options.projection.poisson.solve.max_iterations = 800;
  options.projection.poisson.solve.absolute_tolerance = 1e-12;
  options.projection.poisson.solve.relative_tolerance = 1e-12;
  options.projection.poisson.solve.check_interval = 1;
  options.projection.poisson.mean_tolerance = 1e-12;
  les::Closure wale, smag;
  smag.model = les::Model::Smagorinsky;
  const auto w = les::advance(state, grid, bounds, density, viscosity, wale, seconds(0.0), seconds(0.001), options, body).state.velocity().si_value();
  const auto m = les::advance(state, grid, bounds, density, viscosity, smag, seconds(0.0), seconds(0.001), options, body).state.velocity().si_value();
  const auto u0 = state.velocity().si_value();
  out.writeln("change with WALE =", flat(w.sub(u0).abs().amax())[0], " change with Smagorinsky =", flat(m.sub(u0).abs().amax())[0]);
}
```

Output

```text
change with WALE = 5.551e-17  change with Smagorinsky = 1.155e-06
```
<!-- /example -->

### Example 3

The implicit rule cannot be combined with a closure.

<!-- example: natsci/reference/les/advance_3.cpp -->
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
  const auto grid = periodic(16);
  fluids::StepOptions options;
  options.rule = fluids::StepRule::Imex1;
  try {
    les::advance(start(grid, 0.1, 0.0), grid, density, viscosity, les::Closure{}, seconds(0.0), seconds(0.01), options);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::les::advance: Imex1 needs scalar viscosity; use an explicit rule with a closure
```
<!-- /example -->

## See Also

- [`les::eddy_viscosity`](eddy_viscosity.md) is the model.
- [`fluids::advance`](../flow/advance.md) is the step without a model.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sgs_dissipation.html">
    <span class="label">Previous</span>
    <span class="title">sgs_dissipation</span>
  </a>
</div>
<!-- apiref:nav:end -->
