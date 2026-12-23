# `gas::fixed`

[Back to Compressible flow boundary rules](../gasbounds.md)

The state on a face is prescribed.

## Signature

```cpp
gas::Bound gas::fixed(
    spatial::Face face,
    gas::Primitive state);
```

## What It Does

Sets the ghost cells of the face to the given density, velocity and pressure, so the flux through the face is that between the cell next to it and the held state. Use it where the state outside is known and steady, such as a reservoir, a supersonic inflow or an undisturbed far field. A wave that reaches the face passes into the held state, and a difference between the held state and the gas drives a flow through the face until the gas takes the held state. Where only the pressure is known, use [`gas::outlet`](outlet.md); where the incoming and outgoing waves should be told apart, use [`gas::far`](far.md).

`gas::Bound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `gas::BoundKind` | `Slip`, `Fixed`, `Outlet`, `Far`, `Wall`, `Inlet` or `Blend`. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`state`
: The `gas::Primitive` of the state outside, from [`gas::primitive`](primitive.md). On a face of a tube its density and pressure are rank-0 and its velocity has one component.

## Returns

A `gas::Bound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::boundary`) when the state does not fit the face, at the time the rule is used.

## Practical Examples

### Example 1

A steady stream held at both ends by its own state does not change: the largest change of the density over 0.002 s is rounding.

<!-- example: natsci/reference/gasbounds/fixed_1.cpp -->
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
  const std::int64_t n = 64;
  const auto grid = tube(n, 1.0);
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::full({n}, 30.0, f64), pluss::series::full({n}, 1e5, f64));
  const auto edge = face_state(1.2, 30.0, 1e5);
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::fixed(low(0), edge), gas::fixed(high(0), edge)}), seconds(0.0), seconds(0.002), gas::Model{}, options);
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value();
  out.writeln("largest change of the density =", flat(rho.select(0, rho.size(0) - 1).sub(rho.select(0, 0)).abs().amax())[0]);
}
```

Output

```text
largest change of the density = 0.000e+00
```
<!-- /example -->

### Example 2

A pressure pulse in a tube whose two ends are held at the rest state: the waves of the pulse pass into the held state, and after 0.01 s, about three transits of the tube, the pressure is back at the undisturbed value to rounding.

<!-- example: natsci/reference/gasbounds/fixed_2.cpp -->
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
  const auto edge = face_state(1.2, 0.0, 1e5);
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::fixed(low(0), edge), gas::fixed(high(0), edge)}), seconds(0.0), seconds(0.01), gas::Model{}, options);
  const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
  out.writeln("pulse height at the start =", departure(s, grid, 1e5), " largest departure of the pressure at 0.01 s =", flat(p.sub(1e5).abs().amax().div(1e5))[0]);
}
```

Output

```text
pulse height at the start = 9.9750e-03  largest departure of the pressure at 0.01 s = 6.6939e-14
```
<!-- /example -->

### Example 3

A held state different from the gas inside: the right end is held at 1.1 bar while the gas starts at 1 bar and at rest, with the left end closed. The flow through the face raises the pressure of the whole tube to the held value.

<!-- example: natsci/reference/gasbounds/fixed_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const std::int64_t n = 100;
  const auto grid = tube(n, 1.0);
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  const auto edge = face_state(1.32, 0.0, 1.1e5);
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::slip(low(0)), gas::fixed(high(0), edge)}), seconds(0.0), seconds(0.02), gas::Model{}, options);
  const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
  out.writeln("mean pressure at 0.02 s =", flat(p.mean())[0], " held pressure = 110000");
}
```

Output

```text
mean pressure at 0.02 s = 110000.0  held pressure = 110000
```
<!-- /example -->

## See Also

- [`gas::bounds`](bounds.md) collects the rules of all faces.
- [`gas::step`](../gas/step.md) takes the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slip.html">
    <span class="label">Previous</span>
    <span class="title">slip</span>
  </a>
  <a class="next-link" href="far.html">
    <span class="label">Next</span>
    <span class="title">far</span>
  </a>
</div>
<!-- apiref:nav:end -->
