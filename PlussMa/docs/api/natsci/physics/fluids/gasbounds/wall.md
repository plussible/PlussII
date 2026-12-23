# `gas::wall`

[Back to Compressible flow boundary rules](../gasbounds.md)

A solid wall, at rest or moving.

## Signature

```cpp
gas::Bound gas::wall(spatial::Face face);

gas::Bound gas::wall(
    spatial::Face face,
    common::SeriesQuantity<common::Speed> velocity);
```

## What It Does

A solid wall that no gas crosses. With viscous stress the gas sticks to it: the tangential velocity of the gas at the wall is the velocity of the wall. The first form is a wall at rest; the second a wall that slides along itself with `velocity`, such as the moving plate of a shear flow. The velocity must have no component along the normal of the face, because a wall that moves into the gas would need a moving mesh, and it is refused. The wall is insulating (adiabatic); [`gas::wall_temp`](wall_temp.md) and [`gas::wall_heat`](wall_heat.md) give it a temperature or a heat flux. Without viscosity the gas slips at the wall, and the wall is the same as [`gas::slip`](slip.md).

`gas::Bound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `gas::BoundKind` | `Slip`, `Fixed`, `Outlet`, `Far`, `Wall`, `Inlet` or `Blend`. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`velocity`
: The velocity of the wall, in m/s, with one component per grid axis and no component along the normal of the face; on a tube it can only be zero.

## Returns

A `gas::Bound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when the velocity does not fit the face, is not finite, or has a component along the normal of the face, at the time the rule is used.

## Practical Examples

### Example 1

A wall at rest on both ends, with no viscosity, acts as a slip wall: the rates of the pulse are the same.

<!-- example: natsci/reference/gasbounds/wall_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace gas = pluss::subsp::natsci::physics::fluids::gas;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  // a closed or open tube of the given length, as a one-dimensional box grid of n cells
  const auto tube = [](std::int64_t n, double length) { return spatial::make_box_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))}); };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a gas state in a tube from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p, const gas::Model &model = {}) {
    const auto energy = p.div(model.gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid, model);
  };
  // the density, velocity and pressure on the one-cell face of a tube
  const auto face_state = [&](double rho, double u, double p) {
    return gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, rho, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::make({u})), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, p, f64)));
  };
  // the largest departure of the pressure from p0, as a fraction of p0
  const auto departure = [&](const gas::State &s, const auto &grid, double p0) { return flat(gas::pressure(s, grid).si_value().sub(p0).abs().amax().div(p0))[0]; };
  // the Gaussian pressure pulse of 1% at the middle of a tube of length 1 with the density of an isentropic compression
  const auto pulse = [&](const auto &grid, std::int64_t n) {
    const auto x = centres(n, 1.0);
    const auto p = x.sub(0.5).div(0.05).square().neg().exp().mul(0.01).add(1.0).mul(1e5);
    const auto rho = p.div(1e5).pow(1.0 / 1.4).mul(1.2);
    return build(grid, rho, pluss::series::zeros({n}, f64), p);
  };
  out.print_defaults(PrintOptions{}.sci(3));
  const std::int64_t n = 100;
  const auto grid = tube(n, 1.0);
  const auto s = pulse(grid, n);
  const auto a = gas::rate(s, grid, gas::bounds(grid, {gas::wall(low(0)), gas::wall(high(0))}));
  const auto b = gas::rate(s, grid, gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0))}));
  out.writeln("largest difference of the energy rates =", flat(a.energy.si_value().sub(b.energy.si_value()).abs().amax())[0]);
}
```

Output

```text
largest difference of the energy rates = 0.000e+00
```
<!-- /example -->

### Example 2

Couette flow: two plates 2 mm apart, the one at x = 0 sliding along y at 20 m/s and the other at rest, with a gas of shear viscosity 0.02 Pa s between them. After 0.0015 s, six times the time {math}`H^2/\nu` that the viscosity needs to carry the motion across the gap, the velocity is the linear profile {math}`U(1 - x/H)`. The scheme takes the velocity gradient over two cells, so the cells come in pairs of equal velocity, and the mean of each pair is the value of the profile over it.

<!-- example: natsci/reference/gasbounds/wall_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace gas = pluss::subsp::natsci::physics::fluids::gas;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  // a closed or open tube of the given length, as a one-dimensional box grid of n cells
  const auto tube = [](std::int64_t n, double length) { return spatial::make_box_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))}); };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a gas state in a tube from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p, const gas::Model &model = {}) {
    const auto energy = p.div(model.gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid, model);
  };
  // the density, velocity and pressure on the one-cell face of a tube
  const auto face_state = [&](double rho, double u, double p) {
    return gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, rho, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::make({u})), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, p, f64)));
  };
  // the largest departure of the pressure from p0, as a fraction of p0
  const auto departure = [&](const gas::State &s, const auto &grid, double p0) { return flat(gas::pressure(s, grid).si_value().sub(p0).abs().amax().div(p0))[0]; };
  // the Gaussian pressure pulse of 1% at the middle of a tube of length 1 with the density of an isentropic compression
  const auto pulse = [&](const auto &grid, std::int64_t n) {
    const auto x = centres(n, 1.0);
    const auto p = x.sub(0.5).div(0.05).square().neg().exp().mul(0.01).add(1.0).mul(1e5);
    const auto rho = p.div(1e5).pow(1.0 / 1.4).mul(1.2);
    return build(grid, rho, pluss::series::zeros({n}, f64), p);
  };
  out.print_defaults(PrintOptions{}.fixed(2));
  // Couette flow: the plate at x = 0 slides along y at 20 m/s, the plate at x = H is at rest, and the gas between them is viscous
  const std::int64_t nx = 8, ny = 4;
  const double height = 0.002, h = height / 8.0;
  const auto grid = spatial::make_box_grid({nx, ny}, {ScalarQuantity<common::Length>::from_si(h), ScalarQuantity<common::Length>::from_si(h)});
  const auto zero = pluss::series::zeros({nx, ny}, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(pluss::series::full({nx, ny}, 1.2, f64)),
                           SeriesQuantity<gas::MomDensity>::from_si(zero.unsqueeze(0).unite(std::vector<pluss::Series>{zero.unsqueeze(0)}, 0)),
                           SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({nx, ny}, 1e5 / 0.4, f64)), grid);
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  options.step.transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.02);
  const auto slide = SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0, 20.0}));
  const auto rules = gas::bounds(grid, {gas::wall(low(0), slide), gas::wall(high(0)), gas::outlet(low(1)), gas::outlet(high(1))});
  const auto path = gas::evolve_to(s, grid, rules, seconds(0.0), seconds(0.0015), gas::Model{}, options);
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto mo = path.trajectory.state().get<gas::MomDensity>("momentum").si_value();
  const std::int64_t last = de.size(0) - 1;
  const auto v = mo.select(0, last).select(0, 1).div(de.select(0, last)).mean({1}, false);
  const auto exact = centres(nx, height).div(height).neg().add(1.0).mul(20.0);
  out.writeln("velocity across the gap =", flat(v));
  out.writeln("linear profile          =", flat(exact));
  // the velocity gradient is taken over two cells, so the cells pair up: compare the mean of each pair with the profile over it
  const auto pairs = v.reshape({nx / 2, 2}).mean({1}, false);
  const auto pair_exact = exact.reshape({nx / 2, 2}).mean({1}, false);
  out.writeln("pair means =", flat(pairs), " profile over the pairs =", flat(pair_exact));
  out.writeln("largest difference of the pair means =", flat(pairs.sub(pair_exact).abs().amax())[0], " steps =", path.steps);
}
```

Output

```text
velocity across the gap = [17.51, 17.49, 12.51, 12.49, 7.51, 7.49, 2.51, 2.49]
linear profile          = [18.75, 16.25, 13.75, 11.25, 8.75, 6.25, 3.75, 1.25]
pair means = [17.50, 12.50, 7.50, 2.50]  profile over the pairs = [17.50, 12.50, 7.50, 2.50]
largest difference of the pair means = 0.00  steps = 10420
```
<!-- /example -->

### Example 3

A wall that slides along itself in two dimensions: the lower wall (the face of the second axis at its low side) slides at 20 m/s along x, and the viscous gas next to it is dragged. The rate of the x momentum along y, at one x, from the sliding wall to the wall at rest: the stress of the wall reaches the first two rows. Without viscosity the sliding has no effect.

<!-- example: natsci/reference/gasbounds/wall_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace gas = pluss::subsp::natsci::physics::fluids::gas;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  // a closed or open tube of the given length, as a one-dimensional box grid of n cells
  const auto tube = [](std::int64_t n, double length) { return spatial::make_box_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))}); };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a gas state in a tube from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p, const gas::Model &model = {}) {
    const auto energy = p.div(model.gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid, model);
  };
  // the density, velocity and pressure on the one-cell face of a tube
  const auto face_state = [&](double rho, double u, double p) {
    return gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, rho, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::make({u})), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, p, f64)));
  };
  // the largest departure of the pressure from p0, as a fraction of p0
  const auto departure = [&](const gas::State &s, const auto &grid, double p0) { return flat(gas::pressure(s, grid).si_value().sub(p0).abs().amax().div(p0))[0]; };
  // the Gaussian pressure pulse of 1% at the middle of a tube of length 1 with the density of an isentropic compression
  const auto pulse = [&](const auto &grid, std::int64_t n) {
    const auto x = centres(n, 1.0);
    const auto p = x.sub(0.5).div(0.05).square().neg().exp().mul(0.01).add(1.0).mul(1e5);
    const auto rho = p.div(1e5).pow(1.0 / 1.4).mul(1.2);
    return build(grid, rho, pluss::series::zeros({n}, f64), p);
  };
  out.print_defaults(PrintOptions{}.fixed(2));
  const std::int64_t n = 8;
  const auto grid = spatial::make_box_grid({n, n}, {ScalarQuantity<common::Length>::from_si(0.001), ScalarQuantity<common::Length>::from_si(0.001)});
  const auto rho = pluss::series::full({n, n}, 1.2, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho),
                           SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({n, n}, f64).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros({n, n}, f64).unsqueeze(0)}, 0)),
                           SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({n, n}, 1e5 / 0.4, f64)), grid);
  gas::Options options;
  options.transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.02);
  const auto slide = SeriesQuantity<common::Speed>::from_si(pluss::series::make({20.0, 0.0}));
  const auto rules = gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0)), gas::wall(low(1), slide), gas::wall(high(1))});
  const auto r = gas::rate(s, grid, rules, gas::Model{}, options);
  out.writeln("x momentum rate across the rows, from the sliding wall to the wall at rest =", flat(r.momentum.si_value().select(0, 0).select(0, 3)));
}
```

Output

```text
x momentum rate across the rows, from the sliding wall to the wall at rest = [200000.00, 200000.00, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00]
```
<!-- /example -->

### Example 4

A wall that moves into the gas, and a velocity with the wrong number of components, are refused when the wall is used.

<!-- example: natsci/reference/gasbounds/wall_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace gas = pluss::subsp::natsci::physics::fluids::gas;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  // a closed or open tube of the given length, as a one-dimensional box grid of n cells
  const auto tube = [](std::int64_t n, double length) { return spatial::make_box_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))}); };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a gas state in a tube from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p, const gas::Model &model = {}) {
    const auto energy = p.div(model.gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid, model);
  };
  // the density, velocity and pressure on the one-cell face of a tube
  const auto face_state = [&](double rho, double u, double p) {
    return gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, rho, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::make({u})), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, p, f64)));
  };
  // the largest departure of the pressure from p0, as a fraction of p0
  const auto departure = [&](const gas::State &s, const auto &grid, double p0) { return flat(gas::pressure(s, grid).si_value().sub(p0).abs().amax().div(p0))[0]; };
  // the Gaussian pressure pulse of 1% at the middle of a tube of length 1 with the density of an isentropic compression
  const auto pulse = [&](const auto &grid, std::int64_t n) {
    const auto x = centres(n, 1.0);
    const auto p = x.sub(0.5).div(0.05).square().neg().exp().mul(0.01).add(1.0).mul(1e5);
    const auto rho = p.div(1e5).pow(1.0 / 1.4).mul(1.2);
    return build(grid, rho, pluss::series::zeros({n}, f64), p);
  };
  const std::int64_t n = 16;
  const auto grid = tube(n, 1.0);
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  gas::Options options;
  options.transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.02);
  for (const double speed : {5.0}) {
    try {  // a wall that moves into the gas
      gas::rate(s, grid, gas::bounds(grid, {gas::wall(low(0), SeriesQuantity<common::Speed>::from_si(pluss::series::make({speed}))), gas::slip(high(0))}));
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  }
  try {  // a velocity with too many components
    gas::rate(s, grid, gas::bounds(grid, {gas::wall(low(0), SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0, 0.0}))), gas::slip(high(0))}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::wall: normal wall velocity requires a moving-mesh formulation
natsci::fluids::gas::wall: wall velocity is not broadcastable to the boundary face
```
<!-- /example -->

## See Also

- [`gas::bounds`](bounds.md) collects the rules of all faces.
- [`gas::step`](../gas/step.md) takes the result.
- [`gas::slip`](slip.md) is the wall without friction.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="outlet.html">
    <span class="label">Previous</span>
    <span class="title">outlet</span>
  </a>
  <a class="next-link" href="wall_temp.html">
    <span class="label">Next</span>
    <span class="title">wall_temp</span>
  </a>
</div>
<!-- apiref:nav:end -->
