# `fluids::strain`

[Back to Incompressible flow](../flow.md)

The strain-rate tensor of a velocity field.

## Signature

```cpp
common::SeriesQuantity<common::Frequency> fluids::strain(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::PeriodicGrid& grid);

common::SeriesQuantity<common::Frequency> fluids::strain(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds);
```

## What It Does

The symmetric part of the velocity gradient, {math}`S_{ij} = \tfrac12(\partial_i u_j + \partial_j u_i)`, in every cell: the rate at which fluid elements are deformed without rotating. It is zero for rigid motion, large where the fluid is sheared or stretched, and it sets the viscous dissipation. In two dimensions it has the components `[2, 2]` in front of the grid axes.

## Parameters

`velocity`
: The velocity field.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

## Returns

A `SeriesQuantity<Frequency>` of shape `[components, components, grid axes]`, in 1/s.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the velocity does not match the grid.

## Practical Examples

### Example 1

The Taylor-Green vortex: the diagonal components are {math}`S_{11} = \sin x \sin y` and {math}`S_{22} = -S_{11}`, and the off-diagonal ones vanish.

<!-- example: natsci/reference/flow/strain_1.cpp -->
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
  const auto s = fluids::strain(speed(vortex(grid, 0.1, 0.0)), grid).si_value();
  const auto exact = coordinate(grid, 0).sin().mul(coordinate(grid, 1).sin());
  out.writeln("shape =", s.sizes());
  out.writeln("largest |S11 - sin x sin y| =", flat(s.select(0, 0).select(0, 0).sub(exact).abs().amax())[0], " largest |S22 + S11| =", flat(s.select(0, 1).select(0, 1).add(s.select(0, 0).select(0, 0)).abs().amax())[0]);
  out.writeln("largest |S12| =", flat(s.select(0, 0).select(0, 1).abs().amax())[0]);
}
```

Output

```text
shape = [2, 2, 32, 32]
largest |S11 - sin x sin y| = 6.3515e-03  largest |S22 + S11| = 2.4425e-15
largest |S12| = 9.4369e-16
```
<!-- /example -->

### Example 2

Pure shear: the field {math}`u = \sin y`, {math}`v = 0` has {math}`S_{12} = \tfrac12 \cos y`, so its largest value is close to 0.5.

<!-- example: natsci/reference/flow/strain_2.cpp -->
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
  const auto y = coordinate(grid, 1);
  const auto u = y.sin().unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros_like(y).unsqueeze(0)}, 0);
  const auto s = fluids::strain(speed(u), grid).si_value();
  out.writeln("largest S12 =", flat(s.select(0, 0).select(0, 1).amax())[0], " S11 largest =", flat(s.select(0, 0).select(0, 0).abs().amax())[0]);
}
```

Output

```text
largest S12 = 0.4944  S11 largest = 0.0000
```
<!-- /example -->

### Example 3

A box grid: in the channel the strain is the shear {math}`\tfrac12 \partial u / \partial y`, largest at the walls. The component {math}`S_{12}` down the middle column.

<!-- example: natsci/reference/flow/strain_3.cpp -->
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
  const auto s = fluids::strain(state.velocity(), grid, bounds).si_value();
  out.writeln("S12 across the channel =", flat(s.select(0, 0).select(0, 1).select(0, 5)));
}
```

Output

```text
S12 across the channel = [0.938, 0.812, 0.688, 0.562, 0.438, 0.312, 0.188, 0.062, -0.062, -0.188, -0.312, -0.438, -0.562, -0.688, -0.812, -0.938]
```
<!-- /example -->

## See Also

- [`fluids::vort`](vort.md) is the rotation rate.
- [`fluids::stress`](stress.md) multiplies it by the viscosity.
- [`fluids::flow_stats`](flow_stats.md) gives the dissipation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow_term.html">
    <span class="label">Previous</span>
    <span class="title">flow_term</span>
  </a>
  <a class="next-link" href="vort.html">
    <span class="label">Next</span>
    <span class="title">vort</span>
  </a>
</div>
<!-- apiref:nav:end -->
