# `fluids::mom_rate`

[Back to Incompressible flow](../flow.md)

The acceleration of the fluid from the momentum equation.

## Signature

```cpp
common::SeriesQuantity<common::Acceleration> fluids::mom_rate(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    fluids::FlowForm form = fluids::FlowForm::Advect);

common::SeriesQuantity<common::Acceleration> fluids::mom_rate(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const common::SeriesQuantity<common::Acceleration>& body_force,
    fluids::FlowForm form = fluids::FlowForm::Advect);

common::SeriesQuantity<common::Acceleration> fluids::mom_rate(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const common::SeriesQuantity<fluids::Density>& density,
    const common::SeriesQuantity<fluids::DynamicViscosity>& viscosity,
    fluids::FlowForm form = fluids::FlowForm::Advect);

common::SeriesQuantity<common::Acceleration> fluids::mom_rate(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    fluids::FlowForm form = fluids::FlowForm::Advect);

common::SeriesQuantity<common::Acceleration> fluids::mom_rate(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const common::SeriesQuantity<common::Acceleration>& body_force,
    fluids::FlowForm form = fluids::FlowForm::Advect);
```

## What It Does

The right-hand side of the incompressible momentum equation, {math}`\partial_t\mathbf u = -(\mathbf u\cdot\nabla)\mathbf u - \nabla p/\rho + \nu\nabla^2\mathbf u + \mathbf g`: convection from [`fluids::flow_term`](flow_term.md), the pressure gradient, viscous diffusion, and an optional body force. It is the rate a time step integrates; call it to check a state, to find the acceleration, or to build your own integrator. The version with `SeriesQuantity` density and dynamic viscosity is for a fluid whose properties differ from cell to cell.

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

`density`
: The fluid density, a `ScalarQuantity<fluids::Density>` that is positive, or a `SeriesQuantity<fluids::Density>` with one value per cell for a fluid whose density varies.

`viscosity`
: The kinematic viscosity as a `ScalarQuantity<fluids::KinematicViscosity>` (with a scalar density), or the dynamic viscosity as a `SeriesQuantity<fluids::DynamicViscosity>` with one value per cell (with a density field).

`body_force`
: An acceleration added to the rate, such as gravity, with the shape of the velocity. Omit it for none.

`form`
: The form of the convective term; see [`fluids::flow_term`](flow_term.md).

## Returns

A `SeriesQuantity<Acceleration>` with the shape of the velocity.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the density is not positive, the viscosity is negative, or the body force does not match the velocity in shape, dtype and platform.

## Practical Examples

### Example 1

The Taylor-Green vortex with its exact pressure {math}`p = -(\cos 2x + \cos 2y)/4`: convection and pressure cancel, and what remains is the decay {math}`-2\nu\mathbf u`, to the accuracy of the grid.

<!-- example: natsci/reference/flow/mom_rate_1.cpp -->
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
  const auto u = vortex(grid, 0.1, 0.0);
  const auto p = coordinate(grid, 0).mul(2.0).cos().add(coordinate(grid, 1).mul(2.0).cos()).mul(-0.25);
  const auto st = fluids::make_state(speed(u), pressure(p), grid);
  const auto rate = fluids::mom_rate(st, grid, density, viscosity).si_value();
  out.writeln("largest difference from -2 nu u =", flat(rate.sub(u.mul(-0.2)).abs().amax())[0]);
}
```

Output

```text
largest difference from -2 nu u = 9.8560e-03
```
<!-- /example -->

### Example 2

A body force is added to the rate: a uniform acceleration of 0.5 in the x direction moves only the x component, by exactly that amount.

<!-- example: natsci/reference/flow/mom_rate_2.cpp -->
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
  const auto u = vortex(grid, 0.1, 0.0);
  const auto st = fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  const auto g = pluss::series::full_like(u.select(0, 0), 0.5).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros_like(u.select(0, 0)).unsqueeze(0)}, 0);
  const auto plain = fluids::mom_rate(st, grid, density, viscosity).si_value();
  const auto pushed = fluids::mom_rate(st, grid, density, viscosity, SeriesQuantity<common::Acceleration>::from_si(g)).si_value();
  const auto diff = pushed.sub(plain);
  out.writeln("x component shift =", flat(diff.select(0, 0).amax())[0], " (smallest", flat(diff.select(0, 0).amin())[0], ")  y component shift =", flat(diff.select(0, 1).abs().amax())[0]);
}
```

Output

```text
x component shift = 0.5000  (smallest 0.5000 )  y component shift = 0.0000
```
<!-- /example -->

### Example 3

A box grid: the discrete Poiseuille profile of the channel is an equilibrium of the momentum equation when the body force balances the viscous stress, so the rate is zero.

<!-- example: natsci/reference/flow/mom_rate_3.cpp -->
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
  const auto rate = fluids::mom_rate(state, grid, bounds, density, viscosity, body(seconds(0.0), state)).si_value();
  out.writeln("largest rate =", flat(rate.abs().amax())[0]);
}
```

Output

```text
largest rate = 0.000e+00
```
<!-- /example -->

### Example 4

A negative viscosity is rejected.

<!-- example: natsci/reference/flow/mom_rate_4.cpp -->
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
  const auto st = start(grid, 0.1, 0.0);
  try {
    fluids::mom_rate(st, grid, density, ScalarQuantity<fluids::KinematicViscosity>::from_si(-0.1));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::mom_rate: viscosity must be finite and non-negative
```
<!-- /example -->

## See Also

- [`fluids::flow_term`](flow_term.md), [`fluids::stress`](stress.md) are parts of it.
- [`fluids::advance`](advance.md) integrates it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow_stats.html">
    <span class="label">Previous</span>
    <span class="title">flow_stats</span>
  </a>
  <a class="next-link" href="project.html">
    <span class="label">Next</span>
    <span class="title">project</span>
  </a>
</div>
<!-- apiref:nav:end -->
