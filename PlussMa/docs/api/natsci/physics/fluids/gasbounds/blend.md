# `gas::blend`

[Back to Compressible flow boundary rules](../gasbounds.md)

One rule where a mask is true and another where it is false.

## Signature

```cpp
gas::Bound gas::blend(
    pluss::Series mask,
    gas::Bound when_true,
    gas::Bound when_false);
```

## What It Does

Joins two rules on the same face, cell by cell along the face: where `mask` is true the cell is governed by `when_true`, elsewhere by `when_false`. Use it where a face is partly an inlet and partly a wall, such as a jet entering a chamber. The mask has one value per cell of the face, or one value (a rank-0 series) for the whole face, as on a tube. Either rule may itself be a blend.

`gas::Bound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `gas::BoundKind` | `Slip`, `Fixed`, `Outlet`, `Far`, `Wall`, `Inlet` or `Blend`. |
| `mask()` | `std::optional<Series>` | The Bool mask of a blend. |

## Parameters

`mask`
: A Bool series: one value per cell of the face, or rank-0.

`when_true`
: The rule where the mask is true.

`when_false`
: The rule where the mask is false. It must cover the same face as `when_true`.

## Returns

A `gas::Bound` of kind `Blend`, covering the face of the two rules.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::blend`) when the mask is not Bool or the two rules cover different faces. A mask that does not fit the face is refused when the rule is used.

## Practical Examples

### Example 1

A rank-0 mask selects one rule for the whole face of a tube: the result is exactly that of the rule chosen, so the rates agree with the direct ones.

<!-- example: natsci/reference/gasbounds/blend_1.cpp -->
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
  const auto yes = pluss::series::full({}, 1.0, f64).gt(0.5), no = pluss::series::full({}, 0.0, f64).gt(0.5);
  const auto direct = gas::rate(s, grid, gas::bounds(grid, {gas::slip(low(0)), gas::outlet(high(0))}));
  const auto a = gas::rate(s, grid, gas::bounds(grid, {gas::blend(yes, gas::slip(low(0)), gas::outlet(low(0))), gas::outlet(high(0))}));
  const auto b = gas::rate(s, grid, gas::bounds(grid, {gas::blend(no, gas::outlet(low(0)), gas::slip(low(0))), gas::outlet(high(0))}));
  out.writeln("largest differences from the direct rule =", flat(a.energy.si_value().sub(direct.energy.si_value()).abs().amax())[0], flat(b.energy.si_value().sub(direct.energy.si_value()).abs().amax())[0]);
}
```

Output

```text
largest differences from the direct rule = 0.000e+00 0.000e+00
```
<!-- /example -->

### Example 2

A jet through half of a wall: in a two-dimensional box a stream of 50 m/s fills the box, and the left face is a fixed inflow of that stream in its lower half and a closed wall in its upper half. After 0.0005 s the cells next to the lower half still move at 50 m/s while those next to the upper half have been slowed by the wall. The velocity of the first column of cells is shown, from the bottom row to the top row.

<!-- example: natsci/reference/gasbounds/blend_2.cpp -->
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
  const std::int64_t n = 8;
  const auto grid = spatial::make_box_grid({n, n}, {ScalarQuantity<common::Length>::from_si(0.125), ScalarQuantity<common::Length>::from_si(0.125)});
  const auto rho = pluss::series::full({n, n}, 1.2, f64);
  const auto mom = rho.mul(50.0).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros({n, n}, f64).unsqueeze(0)}, 0);
  const auto energy = pluss::series::full({n, n}, 1e5 / 0.4, f64).add(rho.mul(1250.0));
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(mom), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  const auto stream = gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({n}, 1.2, f64)),
                                     SeriesQuantity<common::Speed>::from_si(pluss::series::full({n}, 50.0, f64).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros({n}, f64).unsqueeze(0)}, 0)),
                                     SeriesQuantity<common::Pressure>::from_si(pluss::series::full({n}, 1e5, f64)));
  const auto lower = centres(n, 1.0).lt(0.5);
  const auto rules = gas::bounds(grid, {gas::blend(lower, gas::fixed(low(0), stream), gas::slip(low(0))), gas::outlet(high(0)), gas::slip(low(1)), gas::slip(high(1))});
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, rules, seconds(0.0), seconds(0.0005), gas::Model{}, options);
  const auto mo = path.trajectory.state().get<gas::MomDensity>("momentum").si_value();
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  const std::int64_t last = de.size(0) - 1;
  const auto u = mo.select(0, last).select(0, 0).div(de.select(0, last));
  out.writeln("velocity of the first column =", flat(u.select(0, 0)));
}
```

Output

```text
velocity of the first column = [50.0, 50.0, 50.3, 51.1, 14.7, 13.5, 13.3, 13.3]
```
<!-- /example -->

### Example 3

A mask that is not Bool is refused, and so are two rules on different faces.

<!-- example: natsci/reference/gasbounds/blend_3.cpp -->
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
  try {
    gas::blend(pluss::series::full({}, 1.0, f64), gas::slip(low(0)), gas::outlet(low(0)));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    gas::blend(pluss::series::full({}, 1.0, f64).gt(0.5), gas::slip(low(0)), gas::outlet(high(0)));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::blend: mask must have Bool dtype
natsci::fluids::gas::blend: both rules must target the same face
```
<!-- /example -->

## See Also

- [`gas::bounds`](bounds.md) collects the rules of all faces.
- [`gas::step`](../gas/step.md) takes the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="inlet.html">
    <span class="label">Previous</span>
    <span class="title">inlet</span>
  </a>
  <a class="next-link" href="bounds.html">
    <span class="label">Next</span>
    <span class="title">bounds</span>
  </a>
</div>
<!-- apiref:nav:end -->
