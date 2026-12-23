# `les::eddy_viscosity`

[Back to Large-eddy simulation](../les.md)

The subgrid eddy viscosity of a resolved flow.

## Signature

```cpp
common::SeriesQuantity<fluids::KinematicViscosity> les::eddy_viscosity(
    const fluids::IncompressibleState& state,
    const spatial::PeriodicGrid& grid,
    const les::Closure& closure = {});

common::SeriesQuantity<fluids::KinematicViscosity> les::eddy_viscosity(
    const fluids::IncompressibleState& state,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const les::Closure& closure = {});
```

## What It Does

In a large-eddy simulation the grid resolves the large eddies and a model stands in for the small ones: an extra viscosity {math}`\nu_t` that drains energy from the resolved flow the way the unresolved eddies would. This function computes it in every cell from the velocity gradient of the state. The model adds to the molecular viscosity as {math}`\nu + \nu_t`; [`les::advance`](advance.md) does that for you.

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`grid`
: A `spatial::PeriodicGrid` or, with `bounds`, a `spatial::BoxGrid`.

`bounds`
: The `fluids::FlowBounds` of a box grid; not used with a periodic grid.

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

## Returns

A `SeriesQuantity<fluids::KinematicViscosity>` with the shape of the pressure field, in m squared per s.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::les::`) when a constant, the width or the test ratio is invalid, or the dynamic model is used on a box grid, which has no homogeneous direction.

## Practical Examples

### Example 1

Smagorinsky on the Taylor-Green vortex, where {math}`|S| = 2|\sin x \sin y|` and {math}`\Delta` is the grid spacing: the difference from {math}`(C_s\Delta)^2|S|`.

<!-- example: natsci/reference/les/eddy_viscosity_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto grid = periodic(32);
  les::Closure closure;
  closure.model = les::Model::Smagorinsky;
  const auto nut = les::eddy_viscosity(start(grid, 0.1, 0.0), grid, closure).si_value();
  const double delta = two_pi / 32.0;
  const auto exact = coordinate(grid, 0).sin().mul(coordinate(grid, 1).sin()).abs().mul(2.0 * 0.17 * 0.17 * delta * delta);
  out.writeln("largest eddy viscosity =", flat(nut.amax())[0], " largest difference from the formula =", flat(nut.sub(exact).abs().amax())[0]);
}
```

Output

```text
largest eddy viscosity = 2.19281e-03  largest difference from the formula = 1.41536e-05
```
<!-- /example -->

### Example 2

In pure shear, {math}`u = \sin y`, the WALE model gives no eddy viscosity and Smagorinsky does.

<!-- example: natsci/reference/les/eddy_viscosity_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto grid = periodic(32);
  const auto y = coordinate(grid, 1);
  const auto u = y.sin().unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros_like(y).unsqueeze(0)}, 0);
  const auto st = fluids::make_state(speed(u), pressure(y.mul(0.0)), grid);
  les::Closure smag;
  smag.model = les::Model::Smagorinsky;
  out.writeln("WALE =", flat(les::eddy_viscosity(st, grid).si_value().amax())[0], " Smagorinsky =", flat(les::eddy_viscosity(st, grid, smag).si_value().amax())[0]);
}
```

Output

```text
WALE = 0.00000e+00  Smagorinsky = 1.10171e-03
```
<!-- /example -->

### Example 3

A larger constant and an explicit width: the eddy viscosity grows with the square of each.

<!-- example: natsci/reference/les/eddy_viscosity_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto grid = periodic(32);
  const auto st = start(grid, 0.1, 0.0);
  les::Closure a, b;
  a.model = b.model = les::Model::Smagorinsky;
  b.constant = 0.34;
  b.width = 2.0 * two_pi / 32.0;
  const auto nut_a = les::eddy_viscosity(st, grid, a).si_value().amax();
  const auto nut_b = les::eddy_viscosity(st, grid, b).si_value().amax();
  out.writeln("ratio =", flat(nut_b.div(nut_a))[0], " (2 x 2 squared = 16)");
}
```

Output

```text
ratio = 16.0000  (2 x 2 squared = 16)
```
<!-- /example -->

### Example 4

The dynamic model on a field with several scales, with the averages taken locally (`local_average`; the global average of this field comes out zero to rounding): the constant comes from the field itself, and without clipping the eddy viscosity may go negative where energy is returned to the resolved flow.

<!-- example: natsci/reference/les/eddy_viscosity_4.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto grid = periodic(32);
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  // a field with many scales: a sum of modes of wavenumber 1, 3, 7 and 11 with shifted phases
  pluss::Series u = pluss::series::zeros_like(x), v = pluss::series::zeros_like(x);
  for (const double k : {1.0, 3.0, 7.0, 11.0}) {
    u = u.add(y.mul(k).add(k * k).sin().mul(x.mul(k + 1.0).cos()).div(k));
    v = v.add(x.mul(k).sub(0.3 * k).cos().mul(y.mul(k + 2.0).sin()).div(k));
  }
  const auto st = fluids::make_state(speed(u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0)), pressure(x.mul(0.0)), grid);
  les::Closure clipped, free;
  clipped.model = free.model = les::Model::DynamicSmagorinsky;
  free.clip = false;
  clipped.local_average = free.local_average = true;
  const auto a = les::eddy_viscosity(st, grid, clipped).si_value();
  const auto b = les::eddy_viscosity(st, grid, free).si_value();
  out.writeln("clipped: smallest =", flat(a.amin())[0], " largest =", flat(a.amax())[0]);
  out.writeln("free   : smallest =", flat(b.amin())[0], " largest =", flat(b.amax())[0]);
}
```

Output

```text
clipped: smallest = 0.00000e+00  largest = 6.49110e-03
free   : smallest = -6.49110e-03  largest = 6.49110e-03
```
<!-- /example -->

### Example 5

A box grid: in the channel the strain is {math}`|S| = |\mathrm du/\mathrm dy|`, so the Smagorinsky viscosity is {math}`(C_s\Delta)^2|\mathrm du/\mathrm dy|` in the interior rows, with {math}`\Delta = \sqrt{h_x h_y}`.

<!-- example: natsci/reference/les/eddy_viscosity_5.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  les::Closure closure;
  closure.model = les::Model::Smagorinsky;
  const auto nut = les::eddy_viscosity(state, grid, bounds, closure).si_value();
  const double delta = std::sqrt((1.0 / nx) * hy);
  const auto dudy = j.sub(mid).mul(2.0 * g * curve / hy).abs();
  const auto exact = dudy.mul(0.17 * 0.17 * delta * delta);
  const auto column = nut.select(0, 4);
  const auto interior = j.gt(0.5).to(pluss::ScalarType::Float64).mul(j.lt(ny - 1.5).to(pluss::ScalarType::Float64));
  out.writeln("largest difference from the formula over the interior rows =", flat(column.sub(exact).abs().mul(interior).amax())[0], " largest value =", flat(column.amax())[0]);
}
```

Output

```text
largest difference from the formula over the interior rows = 0.00000e+00  largest value = 3.38672e-04
```
<!-- /example -->

### Example 6

The dynamic model has no homogeneous direction on a box grid and is rejected there.

<!-- example: natsci/reference/les/eddy_viscosity_6.cpp -->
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
  les::Closure closure;
  closure.model = les::Model::DynamicSmagorinsky;
  try {
    les::eddy_viscosity(state, grid, bounds, closure);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::les: the dynamic model needs homogeneous directions (periodic grids)
```
<!-- /example -->

## See Also

- [`les::sgs_dissipation`](sgs_dissipation.md) is the energy the model removes.
- [`les::advance`](advance.md) steps a flow with the model.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="sgs_dissipation.html">
    <span class="label">Next</span>
    <span class="title">sgs_dissipation</span>
  </a>
</div>
<!-- apiref:nav:end -->
