# `gas::outlet`

[Back to Compressible flow boundary rules](../gasbounds.md)

An outflow boundary: zero gradient, or a given pressure.

## Signature

```cpp
gas::Bound gas::outlet(spatial::Face face);

gas::Bound gas::outlet(
    spatial::Face face,
    common::SeriesQuantity<common::Pressure> pressure);
```

## What It Does

Lets the gas leave. Without a pressure the density, velocity and pressure of the cell next to the face are carried across (zero gradient); this is the open end of a tube with a flow out of it. With a `pressure` the density and velocity are carried across and the pressure is the given one, which is the back pressure of an outflow. For a supersonic outflow the pressure plays no part and either form is exact; for a subsonic one the back pressure sets the flow.

`gas::Bound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `gas::BoundKind` | `Slip`, `Fixed`, `Outlet`, `Far`, `Wall`, `Inlet` or `Blend`. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`pressure`
: The pressure outside, in Pa, rank-0 on the face of a tube or one value per cell of the face. The first form takes none.

## Returns

A `gas::Bound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::boundary`) when the pressure does not fit the face, at the time the rule is used.

## Practical Examples

### Example 1

A pulse leaves through the open end: after 0.01 s the gas has returned to within a small fraction of its rest pressure. A closed end would keep it.

<!-- example: natsci/reference/gasbounds/outlet_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const std::int64_t n = 200;
  const auto grid = tube(n, 1.0);
  const auto s = pulse(grid, n);
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::outlet(low(0)), gas::outlet(high(0))}), seconds(0.0), seconds(0.01), gas::Model{}, options);
  const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
  out.writeln("largest departure of the pressure at the start =", departure(s, grid, 1e5), " at 0.01 s =", flat(p.sub(1e5).abs().amax().div(1e5))[0]);
}
```

Output

```text
largest departure of the pressure at the start = 9.9750e-03  at 0.01 s = 4.6548e-07
```
<!-- /example -->

### Example 2

A back pressure: the right end opens to 0.9 bar while the gas inside is at 1 bar and at rest, with the left end closed. An expansion wave runs into the tube, and at x = 0.9, which it has passed by 0.002 s, the pressure is the back pressure and the gas moves out at the speed of a simple wave.

<!-- example: natsci/reference/gasbounds/outlet_2.cpp -->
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
  // a back pressure of 0.9 bar: the exit opens and an expansion wave runs into the tube at the speed of sound; behind it
  // the gas moves out with the speed of a simple wave, u = 2c/(gamma-1) (1 - (pb/p)^((gamma-1)/(2 gamma)))
  const std::int64_t n = 100;
  const auto grid = tube(n, 1.0);
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  const auto xs = centres(n, 1.0);
  const auto at = [&](const pluss::Series &field, double position) {
    const auto d = xs.sub(position).abs();
    const auto pick = d.eq(d.amin()).to(f64);
    return flat(field.mul(pick).sum().div(pick.sum()))[0];
  };
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto back = SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, 9e4, f64));
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::slip(low(0)), gas::outlet(high(0), back)}), seconds(0.0), seconds(0.002), gas::Model{}, options);
  const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
  const double c = std::sqrt(1.4 * 1e5 / 1.2);
  out.writeln("at x = 0.9: velocity =", at(u, 0.9), " pressure =", at(p, 0.9));
  out.writeln("simple wave: velocity =", 2.0 * c / 0.4 * (1.0 - std::pow(0.9, 0.4 / 2.8)), " pressure = 90000");
}
```

Output

```text
at x = 0.9: velocity = 25.51  pressure = 90000.04
simple wave: velocity = 25.51  pressure = 90000
```
<!-- /example -->

### Example 3

The two forms agree when the back pressure equals the pressure of the gas: a uniform gas at rest has no rate with either.

<!-- example: natsci/reference/gasbounds/outlet_3.cpp -->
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
  const std::int64_t n = 16;
  const auto grid = tube(n, 1.0);
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  const auto a = gas::rate(s, grid, gas::bounds(grid, {gas::outlet(low(0)), gas::outlet(high(0))}));
  const auto b = gas::rate(s, grid, gas::bounds(grid, {gas::outlet(low(0), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, 1e5, f64))), gas::outlet(high(0))}));
  out.writeln("largest rates", flat(a.energy.si_value().abs().amax())[0], flat(b.energy.si_value().abs().amax())[0]);
}
```

Output

```text
largest rates 0.000e+00 0.000e+00
```
<!-- /example -->

## See Also

- [`gas::bounds`](bounds.md) collects the rules of all faces.
- [`gas::step`](../gas/step.md) takes the result.
- [`gas::far`](far.md) is the non-reflecting condition toward a given state.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="far.html">
    <span class="label">Previous</span>
    <span class="title">far</span>
  </a>
  <a class="next-link" href="wall.html">
    <span class="label">Next</span>
    <span class="title">wall</span>
  </a>
</div>
<!-- apiref:nav:end -->
