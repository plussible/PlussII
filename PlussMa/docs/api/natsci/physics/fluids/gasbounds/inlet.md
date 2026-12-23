# `gas::inlet`

[Back to Compressible flow boundary rules](../gasbounds.md)

An inflow boundary from a stagnation state or a prescribed flow.

## Signature

```cpp
gas::Bound gas::inlet(
    spatial::Face face,
    common::SeriesQuantity<common::Temperature> total_temperature,
    common::SeriesQuantity<common::Pressure> total_pressure,
    pluss::Series direction);

gas::Bound gas::inlet(
    spatial::Face face,
    common::SeriesQuantity<gas::Density> density,
    common::SeriesQuantity<common::Speed> speed,
    pluss::Series direction);
```

## What It Does

Lets gas into the domain. The first form is a reservoir: the gas comes from a stagnation state of `total_temperature` and `total_pressure`, and the flow that enters follows from the isentropic relations and the pressure inside, so the inflow speeds up when the pressure at the end of the tube falls. The second form prescribes the flow: the gas enters with the given `density` and `speed`. In both, `direction` is the direction of the inflow, one component per grid axis, normalised to length one.

`gas::Bound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `gas::BoundKind` | `Slip`, `Fixed`, `Outlet`, `Far`, `Wall`, `Inlet` or `Blend`. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`total_temperature`
: The stagnation temperature of the reservoir, in K.

`total_pressure`
: The stagnation pressure of the reservoir, in Pa.

`density`
: The density of the inflow, in kg per cubic metre.

`speed`
: The speed of the inflow, in m/s.

`direction`
: The direction of the inflow: a series with one entry per grid axis, for example `{1.0}` along a tube.

## Returns

A `gas::Bound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when a value does not fit the face, the direction is not a unit vector pointing into the domain, or the stagnation state has no subsonic inward flow with the gas inside (for instance a stagnation temperature below the temperature of the gas), at the time the rule is used.

## Practical Examples

### Example 1

A reservoir at 300 K and 1.02 bar feeding a tube that ends at 1 bar: the isentropic relations give the Mach number, temperature and speed of the steady inflow. A tube that starts in that state stays in it, so the largest change of the speed over 0.01 s is small.

<!-- example: natsci/reference/gasbounds/inlet_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const std::int64_t n = 100;
  const auto grid = tube(n, 1.0);
  // the steady subsonic inflow from the stagnation state (T0, p0) into a back pressure pb: isentropic relations
  const double t0 = 300.0, p0 = 1.02e5, pb = 1e5, gam = 1.4, rgas = 287.052874;
  const double mach = std::sqrt(5.0 * (std::pow(p0 / pb, (gam - 1.0) / gam) - 1.0));
  const double t_in = t0 / (1.0 + 0.2 * mach * mach);
  const double speed = mach * std::sqrt(gam * rgas * t_in);
  const double rho_in = pb / (rgas * t_in);
  const auto s = build(grid, pluss::series::full({n}, rho_in, f64), pluss::series::full({n}, speed, f64), pluss::series::full({n}, pb, f64));
  const auto total_t = SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, t0, f64));
  const auto total_p = SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, p0, f64));
  const auto back = SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, pb, f64));
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::inlet(low(0), total_t, total_p, pluss::series::make({1.0})), gas::outlet(high(0), back)}), seconds(0.0), seconds(0.01), gas::Model{}, options);
  const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
  out.writeln("Mach number =", mach, " speed =", speed, " temperature =", t_in);
  out.writeln("largest change of the speed in 0.01 s =", flat(u.sub(speed).abs().amax())[0], " of", speed);
}
```

Output

```text
Mach number = 0.168  speed = 58.318  temperature = 298.307
largest change of the speed in 0.01 s = 0.000  of 58.318
```
<!-- /example -->

### Example 2

A prescribed flow: gas enters at 1.2 kg/m³ and 50 m/s into a tube that was at rest. The tube fills with the stream, and after 0.03 s, a little longer than the time of 0.02 s that the stream needs to cross it, the mean velocity and density are those of the inflow, and the pressure is the one the inflow and the open end set, not the pressure at the start.

<!-- example: natsci/reference/gasbounds/inlet_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const std::int64_t n = 100;
  const auto grid = tube(n, 1.0);
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  const auto rho_in = SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, 1.2, f64));
  const auto v_in = SeriesQuantity<common::Speed>::from_si(pluss::series::full({}, 50.0, f64));
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::inlet(low(0), rho_in, v_in, pluss::series::make({1.0})), gas::outlet(high(0))}), seconds(0.0), seconds(0.03), gas::Model{}, options);
  const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
  out.writeln("mean velocity =", flat(u.mean())[0], " mean density =", flat(rho.mean())[0], " mean pressure =", flat(p.mean())[0]);
}
```

Output

```text
mean velocity = 50.000  mean density = 1.200  mean pressure = 122134.058
```
<!-- /example -->

### Example 3

A stronger reservoir drives a faster inflow: the isentropic Mach number and speed for three stagnation pressures into a back pressure of 1 bar. A tube that already holds the steady inflow of each does not change: the largest momentum rate is zero to the digits shown.

<!-- example: natsci/reference/gasbounds/inlet_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  // a stronger reservoir drives a faster inflow: the isentropic Mach number and speed for three stagnation pressures into 1 bar
  const double t0 = 300.0, pb = 1e5, gam = 1.4, rgas = 287.052874;
  for (const double p0 : {1.01e5, 1.02e5, 1.05e5}) {
    const double mach = std::sqrt(5.0 * (std::pow(p0 / pb, (gam - 1.0) / gam) - 1.0));
    const double t_in = t0 / (1.0 + 0.2 * mach * mach);
    const double speed = mach * std::sqrt(gam * rgas * t_in);
    const std::int64_t n = 64;
    const auto grid = tube(n, 1.0);
    const auto s = build(grid, pluss::series::full({n}, pb / (rgas * t_in), f64), pluss::series::full({n}, speed, f64), pluss::series::full({n}, pb, f64));
    const auto total_t = SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, t0, f64));
    const auto total_p = SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, p0, f64));
    const auto back = SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, pb, f64));
    const auto r = gas::rate(s, grid, gas::bounds(grid, {gas::inlet(low(0), total_t, total_p, pluss::series::make({1.0})), gas::outlet(high(0), back)}));
    out.writeln("p0 =", p0, " Mach =", mach, " speed =", speed, " largest momentum rate in the steady state =", flat(r.momentum.si_value().abs().amax())[0]);
  }
}
```

Output

```text
p0 = 101000.000  Mach = 0.119  speed = 41.368  largest momentum rate in the steady state = 0.000
p0 = 102000.000  Mach = 0.168  speed = 58.318  largest momentum rate in the steady state = 0.000
p0 = 105000.000  Mach = 0.265  speed = 91.351  largest momentum rate in the steady state = 0.000
```
<!-- /example -->

### Example 4

A direction with the wrong number of components, and a stagnation temperature below the temperature of the gas, are refused when the inlet is used.

<!-- example: natsci/reference/gasbounds/inlet_4.cpp -->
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
  const auto dir = pluss::series::make({1.0});
  const auto total_t = SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, 200.0, f64));
  try {  // a direction with two components in a tube
    gas::rate(s, grid, gas::bounds(grid, {gas::inlet(low(0), SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, 1.2, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::full({}, 50.0, f64)), pluss::series::make({1.0, 0.0})), gas::slip(high(0))}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {  // a reservoir colder (200 K) than the gas inside (290 K): no inflow has such a stagnation temperature
    gas::rate(s, grid, gas::bounds(grid, {gas::inlet(low(0), total_t, SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, 1e5, f64)), dir), gas::slip(high(0))}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::inlet: inlet direction is not broadcastable to the boundary face
natsci::fluids::gas::inlet: total conditions and outgoing characteristic have no subsonic inward solution
```
<!-- /example -->

## See Also

- [`gas::bounds`](bounds.md) collects the rules of all faces.
- [`gas::step`](../gas/step.md) takes the result.
- [`gas::outlet`](outlet.md) is the matching outflow.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="wall_heat.html">
    <span class="label">Previous</span>
    <span class="title">wall_heat</span>
  </a>
  <a class="next-link" href="blend.html">
    <span class="label">Next</span>
    <span class="title">blend</span>
  </a>
</div>
<!-- apiref:nav:end -->
