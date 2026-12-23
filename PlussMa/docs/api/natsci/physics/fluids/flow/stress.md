# `fluids::stress`

[Back to Incompressible flow](../flow.md)

The viscous stress tensor of a flow.

## Signature

```cpp
common::SeriesQuantity<common::Pressure> fluids::stress(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::DynamicViscosity>& viscosity);

common::SeriesQuantity<common::Pressure> fluids::stress(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::PeriodicGrid& grid,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity);

common::SeriesQuantity<common::Pressure> fluids::stress(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::DynamicViscosity>& viscosity);

common::SeriesQuantity<common::Pressure> fluids::stress(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity);
```

## What It Does

The viscous stress {math}`\tau_{ij} = 2\mu S_{ij}` of a Newtonian fluid: the strain-rate tensor of [`fluids::strain`](strain.md) times twice the dynamic viscosity {math}`\mu`. The viscosity is one number, or one value per cell for a fluid whose viscosity varies (a temperature-dependent or a two-fluid flow).

## Parameters

`velocity`
: The velocity field.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

`viscosity`
: The dynamic viscosity {math}`\mu` in Pa s: a `ScalarQuantity<fluids::DynamicViscosity>` (not negative) or a `SeriesQuantity<fluids::DynamicViscosity>` of the grid shape.

## Returns

A `SeriesQuantity<Pressure>` of shape `[components, components, grid axes]`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the velocity or the viscosity field does not match the grid, or the viscosity is negative.

## Practical Examples

### Example 1

With {math}`\mu = 0.1` the stress of the Taylor-Green vortex is {math}`0.2 \sin x \sin y` on the diagonal.

<!-- example: natsci/reference/flow/stress_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto grid = periodic(32);
  const auto mu = ScalarQuantity<fluids::DynamicViscosity>::from_si(0.1);
  const auto t = fluids::stress(speed(vortex(grid, 0.1, 0.0)), grid, mu).si_value();
  const auto exact = coordinate(grid, 0).sin().mul(coordinate(grid, 1).sin()).mul(0.2);
  out.writeln("largest difference of tau11 from 0.2 sin x sin y =", flat(t.select(0, 0).select(0, 0).sub(exact).abs().amax())[0]);
}
```

Output

```text
largest difference of tau11 from 0.2 sin x sin y = 1.2703e-03
```
<!-- /example -->

### Example 2

A viscosity that varies from cell to cell: twice as viscous in the right half of the box doubles the stress there.

<!-- example: natsci/reference/flow/stress_2.cpp -->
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
  const auto u = speed(vortex(grid, 0.1, 0.0));
  const auto x = coordinate(grid, 0);
  const auto mu_field = SeriesQuantity<fluids::DynamicViscosity>::from_si(x.gt(std::numbers::pi).to(pluss::ScalarType::Float64).add(1.0).mul(0.1));
  const auto uniform = fluids::stress(u, grid, ScalarQuantity<fluids::DynamicViscosity>::from_si(0.1)).si_value();
  const auto varied = fluids::stress(u, grid, mu_field).si_value();
  const auto ratio = varied.select(0, 0).select(0, 0).abs().sum().div(uniform.select(0, 0).select(0, 0).abs().sum());
  out.writeln("sum of |tau11| with the varying viscosity over the uniform one =", flat(ratio)[0], " (1.5 for half the box doubled)");
}
```

Output

```text
sum of |tau11| with the varying viscosity over the uniform one = 1.5000  (1.5 for half the box doubled)
```
<!-- /example -->

### Example 3

A box grid: the shear stress of the channel, {math}`\tau_{12} = \mu\,\partial u/\partial y`, is largest at the walls.

<!-- example: natsci/reference/flow/stress_3.cpp -->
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
  const auto t = fluids::stress(state.velocity(), grid, bounds, ScalarQuantity<fluids::DynamicViscosity>::from_si(nu)).si_value();
  out.writeln("tau12 across the channel =", flat(t.select(0, 0).select(0, 1).select(0, 5)));
}
```

Output

```text
tau12 across the channel = [0.375, 0.325, 0.275, 0.225, 0.175, 0.125, 0.075, 0.025, -0.025, -0.075, -0.125, -0.175, -0.225, -0.275, -0.325, -0.375]
```
<!-- /example -->

### Example 4

A negative viscosity is rejected.

<!-- example: natsci/reference/flow/stress_4.cpp -->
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
  const auto u = speed(vortex(grid, 0.1, 0.0));
  try {
    fluids::stress(u, grid, ScalarQuantity<fluids::DynamicViscosity>::from_si(-1.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::stress: dynamic viscosity must be finite and non-negative
```
<!-- /example -->

## See Also

- [`fluids::strain`](strain.md) is the tensor that is scaled.
- [`fluids::mom_rate`](mom_rate.md) uses the stress in the momentum equation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="vort.html">
    <span class="label">Previous</span>
    <span class="title">vort</span>
  </a>
  <a class="next-link" href="flow_stats.html">
    <span class="label">Next</span>
    <span class="title">flow_stats</span>
  </a>
</div>
<!-- apiref:nav:end -->
