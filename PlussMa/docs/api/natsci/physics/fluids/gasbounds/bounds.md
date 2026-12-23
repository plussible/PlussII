# `gas::bounds`

[Back to Compressible flow boundary rules](../gasbounds.md)

The rules of all faces of a box grid.

## Signature

```cpp
gas::Bounds gas::bounds(
    const spatial::BoxGrid& grid,
    std::vector<gas::Bound> rules);

gas::Bounds gas::bounds(
    const spatial::BoxGrid& grid,
    std::initializer_list<gas::Bound> rules);
```

## What It Does

Collects one rule for each face of the grid: two for every axis. The rules can be given in any order, since each carries its face. The result is what [`gas::rate`](../gas/rate.md), [`gas::step`](../gas/step.md), [`gas::evolve`](../gas/evolve.md) and [`gas::evolve_to`](../gas/evolve_to.md) take for a box grid.

`gas::Bounds` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `at(axis, side)` | `const gas::Bound&` | The rule of the face of the axis and side (`spatial::Side::Low` or `High`). |
| `dim()` | `std::int64_t` | The number of axes. |

`gas::BoundKind` values, as `kind()` returns them: `Slip` 0, `Fixed` 1, `Outlet` 2, `Far` 3, `Wall` 4, `Inlet` 5 and `Blend` 6.

## Parameters

`grid`
: The `spatial::BoxGrid` the rules are for; it fixes how many faces there are.

`rules`
: The rules, one for each face, as a vector or a braced list.

## Returns

A `gas::Bounds`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::bounds`) when a face has no rule, has two, or lies on an axis that the grid does not have. `at` raises when the axis is out of range.

## Practical Examples

### Example 1

The rules of a tube: a wall at the left end and an open right end. The rules are read back from the face they cover.

<!-- example: natsci/reference/gasbounds/bounds_1.cpp -->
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
  const auto grid = tube(10, 1.0);
  const auto rules = gas::bounds(grid, {gas::outlet(high(0)), gas::wall(low(0))});
  out.writeln("axes =", rules.dim(), " left kind =", static_cast<int>(rules.at(0, spatial::Side::Low).kind()), " right kind =", static_cast<int>(rules.at(0, spatial::Side::High).kind()));
}
```

Output

```text
axes = 1  left kind = 4  right kind = 2
```
<!-- /example -->

### Example 2

A two-dimensional box given in a scrambled order, from a vector: the kinds come back for the faces they were given for.

<!-- example: natsci/reference/gasbounds/bounds_2.cpp -->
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
  const auto grid = spatial::make_box_grid({8, 8}, {ScalarQuantity<common::Length>::from_si(0.1), ScalarQuantity<common::Length>::from_si(0.1)});
  const std::vector<gas::Bound> list = {gas::slip(high(1)), gas::outlet(high(0)), gas::wall(low(1)), gas::slip(low(0))};
  const auto rules = gas::bounds(grid, list);
  for (std::int64_t axis = 0; axis < 2; ++axis)
    out.writeln("axis", axis, " low kind =", static_cast<int>(rules.at(axis, spatial::Side::Low).kind()), " high kind =", static_cast<int>(rules.at(axis, spatial::Side::High).kind()));
}
```

Output

```text
axis 0  low kind = 0  high kind = 2
axis 1  low kind = 4  high kind = 0
```
<!-- /example -->

### Example 3

Rules in use: the same box with every face closed, run for 0.0005 s, conserves the total mass and energy of a pressure pulse to rounding.

<!-- example: natsci/reference/gasbounds/bounds_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const std::int64_t n = 32;
  const auto grid = spatial::make_box_grid({n, n}, {ScalarQuantity<common::Length>::from_si(1.0 / 32.0), ScalarQuantity<common::Length>::from_si(1.0 / 32.0)});
  const auto x = centres(n, 1.0);
  const auto r2 = x.reshape({n, 1}).sub(0.5).square().add(x.reshape({1, n}).sub(0.5).square());
  const auto p = r2.div(0.01).neg().exp().mul(0.01).add(1.0).mul(1e5);
  const auto rho = p.div(1e5).pow(1.0 / 1.4).mul(1.2);
  const auto zero = pluss::series::zeros({n, n}, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(zero.unsqueeze(0).unite(std::vector<pluss::Series>{zero.unsqueeze(0)}, 0)), SeriesQuantity<gas::EnergyDensity>::from_si(p.div(0.4)), grid);
  const auto closed = gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0)), gas::slip(low(1)), gas::slip(high(1))});
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, closed, seconds(0.0), seconds(0.0005), gas::Model{}, options);
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value();
  const std::int64_t last = de.size(0) - 1;
  out.writeln("steps =", path.steps, " mass change =", flat(de.select(0, last).sum().sub(de.select(0, 0).sum()))[0], " energy change =", flat(en.select(0, last).sum().sub(en.select(0, 0).sum()))[0]);
}
```

Output

```text
steps = 28  mass change = -2.27374e-13  energy change = 5.96046e-08
```
<!-- /example -->

### Example 4

A face with no rule, and a face with two, are refused; so is a face on an axis the grid does not have.

<!-- example: natsci/reference/gasbounds/bounds_4.cpp -->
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
  const auto grid = tube(10, 1.0);
  try {
    gas::bounds(grid, {gas::slip(low(0))});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    gas::bounds(grid, {gas::slip(low(0)), gas::slip(low(0)), gas::slip(high(0))});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(1))});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::bounds: expected exactly one rule per face
natsci::fluids::gas::bounds: expected exactly one rule per face
natsci::fluids::gas::bounds: face axis is out of range
```
<!-- /example -->

## See Also

- [`gas::slip`](slip.md), [`gas::wall`](wall.md), [`gas::inlet`](inlet.md) and the other rules.
- [`gas::step`](../gas/step.md) takes the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="blend.html">
    <span class="label">Previous</span>
    <span class="title">blend</span>
  </a>
</div>
<!-- apiref:nav:end -->
