# `fluids::flow_term`

[Back to Incompressible flow](../flow.md)

The nonlinear acceleration term of the momentum equation.

## Signature

```cpp
common::SeriesQuantity<common::Acceleration> fluids::flow_term(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::PeriodicGrid& grid,
    fluids::FlowForm form = fluids::FlowForm::Advect);

common::SeriesQuantity<common::Acceleration> fluids::flow_term(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    fluids::FlowForm form = fluids::FlowForm::Advect);
```

## What It Does

The convective term {math}`(\mathbf{u}\cdot\nabla)\mathbf{u}` of the momentum equation, in one of three equivalent forms that differ in what the discrete operator conserves. Use it to inspect the term or to assemble your own equation; [`fluids::mom_rate`](mom_rate.md) puts it together with pressure and viscosity.

## Parameters

`velocity`
: The velocity field.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

`form`
: `fluids::FlowForm::Advect` is the advective form {math}`(\mathbf{u}\cdot\nabla)\mathbf{u}`; `Conserve` is the divergence form {math}`\nabla\cdot(\mathbf{u}\mathbf{u})`, which conserves momentum exactly; `Skew` averages the two, which conserves kinetic energy. Change it when a long run needs one of those conservation properties.

## Returns

A `SeriesQuantity<Acceleration>` with the shape of the velocity, in m/s squared.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the velocity does not match the grid.

## Practical Examples

### Example 1

The advective term of the Taylor-Green vortex is the gradient of a pressure: the field {math}`(\mathbf u\cdot\nabla)\mathbf u = -\nabla p` with {math}`p = -(\cos 2x + \cos 2y)/4`, so the x component is {math}`-\sin(2x)/2`.

<!-- example: natsci/reference/flow/flow_term_1.cpp -->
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
  const auto term = fluids::flow_term(speed(vortex(grid, 0.1, 0.0)), grid).si_value();
  const auto exact = coordinate(grid, 0).mul(2.0).sin().mul(-0.5);
  out.writeln("largest difference of the x component from -sin(2x)/2 =", flat(term.select(0, 0).sub(exact).abs().amax())[0]);
}
```

Output

```text
largest difference of the x component from -sin(2x)/2 = 0.0031
```
<!-- /example -->

### Example 2

The three forms of the term agree to the accuracy of the grid: the largest difference between them on the vortex.

<!-- example: natsci/reference/flow/flow_term_2.cpp -->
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
  const auto u = speed(vortex(grid, 0.1, 0.0));
  const auto a = fluids::flow_term(u, grid, fluids::FlowForm::Advect).si_value();
  const auto c = fluids::flow_term(u, grid, fluids::FlowForm::Conserve).si_value();
  const auto k = fluids::flow_term(u, grid, fluids::FlowForm::Skew).si_value();
  out.writeln("advect - conserve =", flat(a.sub(c).abs().amax())[0], " advect - skew =", flat(a.sub(k).abs().amax())[0]);
}
```

Output

```text
advect - conserve = 9.3623e-03  advect - skew = 4.6812e-03
```
<!-- /example -->

### Example 3

A box grid: the channel profile does not change along the channel, so its convective term is zero.

<!-- example: natsci/reference/flow/flow_term_3.cpp -->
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
  out.writeln("largest term =", flat(fluids::flow_term(state.velocity(), grid, bounds).si_value().abs().amax())[0]);
}
```

Output

```text
largest term = 0.000e+00
```
<!-- /example -->

## See Also

- [`fluids::mom_rate`](mom_rate.md) is the whole right-hand side.
- [`fluids::StepOptions`](advance.md) selects the form of a step.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div_report.html">
    <span class="label">Previous</span>
    <span class="title">div_report</span>
  </a>
  <a class="next-link" href="strain.html">
    <span class="label">Next</span>
    <span class="title">strain</span>
  </a>
</div>
<!-- apiref:nav:end -->
