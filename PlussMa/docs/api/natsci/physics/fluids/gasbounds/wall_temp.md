# `gas::wall_temp`

[Back to Compressible flow boundary rules](../gasbounds.md)

A wall at a given temperature.

## Signature

```cpp
gas::Bound gas::wall_temp(
    spatial::Face face,
    common::SeriesQuantity<common::Temperature> temperature);

gas::Bound gas::wall_temp(
    spatial::Face face,
    common::SeriesQuantity<common::Temperature> temperature,
    common::SeriesQuantity<common::Speed> velocity);
```

## What It Does

A [`gas::wall`](wall.md) whose face is held at `temperature`. Heat flows between the wall and the gas by conduction, so a heat conductivity in the `transport` of the options is needed for it to have an effect; the heat flux through the face is {math}`k (T_w - T)/(h/2)`, where {math}`T` is the temperature of the cell next to the wall and {math}`h/2` its distance to the face. The second form also gives the wall a velocity.

`gas::Bound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `gas::BoundKind` | `Slip`, `Fixed`, `Outlet`, `Far`, `Wall`, `Inlet` or `Blend`. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`temperature`
: The temperature of the wall, in K, rank-0 on the face of a tube or one value per cell of the face.

`velocity`
: The velocity of the wall, as in [`gas::wall`](wall.md).

## Returns

A `gas::Bound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::boundary`) when the temperature or velocity does not fit the face, or is not positive, at the time the rule is used.

## Practical Examples

### Example 1

A hot wall heats the gas next to it: the energy rate of the first cell is the conduction flux through the half cell, {math}`k(T_w-T)/(h/2)/h`, which is compared with the rate computed.

<!-- example: natsci/reference/gasbounds/wall_temp_1.cpp -->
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
  const std::int64_t n = 100;
  const auto grid = tube(n, 1.0);
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  gas::Options options;
  options.transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(0.0253);
  const auto hot = SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, 400.0, f64));
  const auto r = gas::rate(s, grid, gas::bounds(grid, {gas::wall_temp(low(0), hot), gas::slip(high(0))}), gas::Model{}, options);
  const double h = 1.0 / static_cast<double>(n);
  const double t_gas = 1e5 / (1.2 * 287.052874);
  out.writeln("energy rate of the first cell =", flat(r.energy.si_value().select(0, 0))[0], " k (Tw - T)/(h/2)/h =", 0.0253 * (400.0 - t_gas) / (h / 2.0) / h);
}
```

Output

```text
energy rate of the first cell = 55504.88  k (Tw - T)/(h/2)/h = 55504.88
```
<!-- /example -->

### Example 2

A wall at the temperature of the gas has no flux: every rate is zero, whatever the conductivity.

<!-- example: natsci/reference/gasbounds/wall_temp_2.cpp -->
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
  const auto s = build(grid, pluss::series::full({n}, 1.2, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  gas::Options options;
  options.transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(0.0253);
  const double t_gas = 1e5 / (1.2 * 287.052874);
  const auto same = SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, t_gas, f64));
  const auto r = gas::rate(s, grid, gas::bounds(grid, {gas::wall_temp(low(0), same), gas::slip(high(0))}), gas::Model{}, options);
  out.writeln("largest energy rate =", flat(r.energy.si_value().abs().amax())[0]);
}
```

Output

```text
largest energy rate = 2.876e-11
```
<!-- /example -->

### Example 3

A hot wall that slides along itself: the second form, with the lower wall of a two-dimensional box at 400 K and either at rest or sliding at 20 m/s. The sliding wall shears the gas next to it, and the viscous work {math}`\mu U^2/h^2` adds to the conducted heat in the first row.

<!-- example: natsci/reference/gasbounds/wall_temp_3.cpp -->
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
  // a hot wall that slides: the lower wall at 400 K, once at rest and once sliding at 20 m/s along x
  const std::int64_t n = 8;
  const auto grid = spatial::make_box_grid({n, n}, {ScalarQuantity<common::Length>::from_si(0.001), ScalarQuantity<common::Length>::from_si(0.001)});
  const auto zero = pluss::series::zeros({n, n}, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(pluss::series::full({n, n}, 1.2, f64)),
                           SeriesQuantity<gas::MomDensity>::from_si(zero.unsqueeze(0).unite(std::vector<pluss::Series>{zero.unsqueeze(0)}, 0)),
                           SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({n, n}, 1e5 / 0.4, f64)), grid);
  gas::Options options;
  options.transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.02);
  options.transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(0.0253);
  const auto hot = SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, 400.0, f64));
  const auto slide = SeriesQuantity<common::Speed>::from_si(pluss::series::make({20.0, 0.0}));
  const auto sides = [&](const gas::Bound &lower) { return gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0)), lower, gas::wall(high(1))}); };
  const auto still = gas::rate(s, grid, sides(gas::wall_temp(low(1), hot)), gas::Model{}, options);
  const auto moving = gas::rate(s, grid, sides(gas::wall_temp(low(1), hot, slide)), gas::Model{}, options);
  out.writeln("energy rate of the first row: wall at rest =", flat(still.energy.si_value().select(0, 3).select(0, 0))[0], " sliding wall =", flat(moving.energy.si_value().select(0, 3).select(0, 0))[0]);
  out.writeln("difference =", flat(moving.energy.si_value().select(0, 3).select(0, 0).sub(still.energy.si_value().select(0, 3).select(0, 0)))[0], " mu U^2 / h^2 =", 0.02 * 400.0 / (0.001 * 0.001));
}
```

Output

```text
energy rate of the first row: wall at rest = 5550487.9  sliding wall = 13550487.9
difference = 8000000.0  mu U^2 / h^2 = 8000000.0
```
<!-- /example -->

### Example 4

A wall temperature that is not positive is refused; the rule is read when the conduction is evaluated, so a heat conductivity is set.

<!-- example: natsci/reference/gasbounds/wall_temp_4.cpp -->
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
  options.transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(0.0253);
  try {
    gas::rate(s, grid, gas::bounds(grid, {gas::wall_temp(low(0), SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, -5.0, f64))), gas::slip(high(0))}), gas::Model{}, options);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::wall: temperature must be finite and positive
```
<!-- /example -->

## See Also

- [`gas::bounds`](bounds.md) collects the rules of all faces.
- [`gas::step`](../gas/step.md) takes the result.
- [`gas::wall_heat`](wall_heat.md) gives the flux instead of the temperature.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="wall.html">
    <span class="label">Previous</span>
    <span class="title">wall</span>
  </a>
  <a class="next-link" href="wall_heat.html">
    <span class="label">Next</span>
    <span class="title">wall_heat</span>
  </a>
</div>
<!-- apiref:nav:end -->
