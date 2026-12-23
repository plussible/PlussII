# `gas::far`

[Back to Compressible flow boundary rules](../gasbounds.md)

A non-reflecting far-field boundary toward a given state.

## Signature

```cpp
gas::Bound gas::far(
    spatial::Face face,
    gas::Primitive state);
```

## What It Does

A boundary at the edge of a region where the gas is only weakly disturbed: the characteristics that leave the domain are taken from the gas inside and those that come in from `state`. It is the condition for the edge of a computed region around a body, or the end of a tube where the pressure waves should not come back. A wave leaving through it returns with a negligible fraction of its height, unlike one at a [`gas::slip`](slip.md) end. [`gas::fixed`](fixed.md) holds the whole state instead.

`gas::Bound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `gas::BoundKind` | `Slip`, `Fixed`, `Outlet`, `Far`, `Wall`, `Inlet` or `Blend`. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`state`
: The `gas::Primitive` of the undisturbed gas outside.

## Returns

A `gas::Bound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::boundary`) when the state does not fit the face, at the time the rule is used.

## Practical Examples

### Example 1

The same pulse in a tube whose two ends are of three kinds: closed, fixed and far. After 0.01 s the closed tube still holds a part of the pulse, since its walls reflect it; with fixed or far ends the pulse has left.

<!-- example: natsci/reference/gasbounds/far_1.cpp -->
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
  const std::vector<std::pair<const char *, gas::Bounds>> kinds = {
      {"slip", gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0))})},
      {"fixed", gas::bounds(grid, {gas::fixed(low(0), edge), gas::fixed(high(0), edge)})},
      {"far", gas::bounds(grid, {gas::far(low(0), edge), gas::far(high(0), edge)})}};
  for (const auto &[name, rules] : kinds) {
    const auto path = gas::evolve_to(s, grid, rules, seconds(0.0), seconds(0.01), gas::Model{}, options);
    const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
    out.writeln(name, " largest departure of the pressure at 0.01 s =", flat(p.sub(1e5).abs().amax().div(1e5))[0]);
  }
}
```

Output

```text
slip  largest departure of the pressure at 0.01 s = 4.2106e-03
fixed  largest departure of the pressure at 0.01 s = 6.6939e-14
far  largest departure of the pressure at 0.01 s = 2.0203e-06
```
<!-- /example -->

### Example 2

A far end also holds the mean pressure: with the left end closed and the right end far toward 1 bar, the pulse leaves and the pressure returns to 1 bar.

<!-- example: natsci/reference/gasbounds/far_2.cpp -->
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
  const std::int64_t n = 200;
  const auto grid = tube(n, 1.0);
  const auto s = pulse(grid, n);
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, gas::bounds(grid, {gas::slip(low(0)), gas::far(high(0), face_state(1.2, 0.0, 1e5))}), seconds(0.0), seconds(0.01), gas::Model{}, options);
  const auto last = path.trajectory.state().get<gas::Density>("density").si_value().size(0) - 1;
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value().select(0, last);
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value().select(0, last);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value().select(0, last);
  const auto u = mom.select(0, 0).div(rho);
  const auto p = en.sub(mom.select(0, 0).mul(u).mul(0.5)).mul(0.4);
  out.writeln("mean pressure at the start =", flat(gas::pressure(s, grid).si_value().mean())[0], " at 0.01 s =", flat(p.mean())[0]);
}
```

Output

```text
mean pressure at the start = 100088.623  at 0.01 s = 99999.634
```
<!-- /example -->

### Example 3

A state whose density has the wrong shape for the face is refused when the rule is used.

<!-- example: natsci/reference/gasbounds/far_3.cpp -->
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
  const auto bad = gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({1}, 1.2, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0})), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, 1e5, f64)));
  try {
    gas::rate(s, grid, gas::bounds(grid, {gas::far(low(0), bad), gas::slip(high(0))}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::boundary: boundary density is not broadcastable to the boundary face
```
<!-- /example -->

## See Also

- [`gas::bounds`](bounds.md) collects the rules of all faces.
- [`gas::step`](../gas/step.md) takes the result.
- [`gas::outlet`](outlet.md) is the zero-gradient outflow.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fixed.html">
    <span class="label">Previous</span>
    <span class="title">fixed</span>
  </a>
  <a class="next-link" href="outlet.html">
    <span class="label">Next</span>
    <span class="title">outlet</span>
  </a>
</div>
<!-- apiref:nav:end -->
