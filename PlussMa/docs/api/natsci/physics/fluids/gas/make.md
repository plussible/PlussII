# `gas::make`

[Back to Compressible gas dynamics](../gas.md)

A gas state from density, momentum density and energy density.

## Signature

```cpp
gas::State gas::make(
    const common::SeriesQuantity<gas::Density>& density,
    const common::SeriesQuantity<gas::MomDensity>& momentum,
    const common::SeriesQuantity<gas::EnergyDensity>& energy,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model = {});

gas::State gas::make(
    const common::SeriesQuantity<gas::Density>& density,
    const common::SeriesQuantity<gas::MomDensity>& momentum,
    const common::SeriesQuantity<gas::EnergyDensity>& energy,
    const spatial::BoxGrid& grid,
    const gas::Model& model = {});
```

## What It Does

Collects the three conserved fields of a compressible gas, which the other functions of this family take: the density {math}`\rho`, the momentum density {math}`\rho\mathbf u` and the total energy density {math}`E = p/(\gamma-1) + \tfrac12\rho|\mathbf u|^2`. It checks that they fit the grid and that the density and the pressure that follow from them are above the floors of the model. Any axes before the field axes are a batch of independent flows. Use [`gas::pressure`](pressure.md) and [`gas::velocity`](velocity.md) to read the primitive variables back.

`gas::State` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `density()` | `SeriesQuantity<gas::Density>` | {math}`\rho`, shape `[..., grid axes]`. |
| `momentum()` | `SeriesQuantity<gas::MomDensity>` | {math}`\rho\mathbf u`, shape `[..., components, grid axes]`. |
| `energy()` | `SeriesQuantity<gas::EnergyDensity>` | {math}`E`, shape `[..., grid axes]`. |

## Parameters

`density`
: The density in kg per cubic metre, finite and above `model.rho_floor`.

`momentum`
: The momentum density in kg per square metre per second, with the component axis in front of the grid axes.

`energy`
: The total energy density in J per cubic metre, large enough that the pressure is above `model.p_floor`.

`grid`
: A `spatial::PeriodicGrid` or, where the signature has `rules`, a `spatial::BoxGrid`.

`model`
: `gas::Model` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `gamma` | `double` | `1.4` | The ratio of specific heats; it must exceed 1. Use 5/3 for a monatomic gas. |
| `rho_floor` | `double` | `1e-12` | The smallest density that counts as valid. |
| `p_floor` | `double` | `1e-12` | The smallest pressure that counts as valid. |
| `gas_constant` | `ScalarQuantity<gas::SpecificGasConstant>` | 287.052874 J/(kg K) | The specific gas constant {math}`R` of the gas, which sets the temperature; the default is dry air. |

## Returns

A `gas::State`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when a field is not finite, the shapes do not match the grid, the density or the pressure is below its floor, or the model is invalid.

## Practical Examples

### Example 1

A uniform gas at rest at sea-level conditions on 8 cells: density 1.225 kg/m3, pressure 101325 Pa, no velocity. The energy density is {math}`p/(\gamma - 1)`.

<!-- example: natsci/reference/gas/make_1.cpp -->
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
  const double gamma = 1.4;  // the default ratio of specific heats
  const auto make_grid = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_periodic_grid({n}, {h});
  };
  const auto make_box = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_box_grid({n}, {h});
  };
  // the cell centres of a one-dimensional grid of the given length
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (the velocity has one component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto sod_row = [&](const pluss::Series &x) {  // density and pressure of the Sod problem with the diaphragm at 0.5
    const auto left = x.lt(0.5).to(f64);
    return std::make_pair(left.mul(0.875).add(0.125), left.mul(0.9).add(0.1));
  };
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto grid = make_grid(8, 1.0);
  const auto ones = pluss::series::ones({8}, f64);
  const auto s = build(grid, ones.mul(1.225), pluss::series::zeros({8}, f64), ones.mul(101325.0));
  out.writeln("density shape =", s.density().si_value().sizes(), " momentum shape =", s.momentum().si_value().sizes());
  out.writeln("energy density =", flat(s.energy().si_value().select(0, 0)), " p/(gamma-1) =", 101325.0 / 0.4);
}
```

Output

```text
density shape = [8]  momentum shape = [1, 8]
energy density = [253312.50]  p/(gamma-1) = 253312.50
```
<!-- /example -->

### Example 2

A two-dimensional state: the momentum has two components in front of the 4 by 4 grid, and a batch of two flows puts a batch axis in front of everything.

<!-- example: natsci/reference/gas/make_2.cpp -->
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
  const double gamma = 1.4;  // the default ratio of specific heats
  const auto make_grid = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_periodic_grid({n}, {h});
  };
  const auto make_box = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_box_grid({n}, {h});
  };
  // the cell centres of a one-dimensional grid of the given length
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (the velocity has one component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto sod_row = [&](const pluss::Series &x) {  // density and pressure of the Sod problem with the diaphragm at 0.5
    const auto left = x.lt(0.5).to(f64);
    return std::make_pair(left.mul(0.875).add(0.125), left.mul(0.9).add(0.1));
  };
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto h = ScalarQuantity<common::Length>::from_si(0.25);
  const auto grid = spatial::make_periodic_grid({4, 4}, {h, h});
  const auto rho = pluss::series::ones({2, 4, 4}, f64);
  const auto mom = pluss::series::zeros({2, 2, 4, 4}, f64);
  const auto energy = pluss::series::full({2, 4, 4}, 2.5, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(mom), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  out.writeln("density", s.density().si_value().sizes(), " momentum", s.momentum().si_value().sizes(), " energy", s.energy().si_value().sizes());
}
```

Output

```text
density [2, 4, 4]  momentum [2, 2, 4, 4]  energy [2, 4, 4]
```
<!-- /example -->

### Example 3

A box grid takes the same fields. A model with the ratio 5/3 of a monatomic gas changes which energy density gives a pressure of 1: {math}`E = p/(\gamma - 1)`.

<!-- example: natsci/reference/gas/make_3.cpp -->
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
  const double gamma = 1.4;  // the default ratio of specific heats
  const auto make_grid = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_periodic_grid({n}, {h});
  };
  const auto make_box = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_box_grid({n}, {h});
  };
  // the cell centres of a one-dimensional grid of the given length
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (the velocity has one component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto sod_row = [&](const pluss::Series &x) {  // density and pressure of the Sod problem with the diaphragm at 0.5
    const auto left = x.lt(0.5).to(f64);
    return std::make_pair(left.mul(0.875).add(0.125), left.mul(0.9).add(0.1));
  };
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto grid = make_box(8, 1.0);
  gas::Model model;
  model.gamma = 5.0 / 3.0;
  const auto rho = pluss::series::ones({8}, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({1, 8}, f64)),
                           SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({8}, 1.5, f64)), grid, model);
  out.writeln("pressure =", flat(gas::pressure(s, grid, model).si_value().select(0, 0)), " (1.5 x (5/3 - 1) = 1)");
}
```

Output

```text
pressure = [1.000]  (1.5 x (5/3 - 1) = 1)
```
<!-- /example -->

### Example 4

A state with a negative density, and one whose energy is too small for a positive pressure, are rejected.

<!-- example: natsci/reference/gas/make_4.cpp -->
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
  const double gamma = 1.4;  // the default ratio of specific heats
  const auto make_grid = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_periodic_grid({n}, {h});
  };
  const auto make_box = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_box_grid({n}, {h});
  };
  // the cell centres of a one-dimensional grid of the given length
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (the velocity has one component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto sod_row = [&](const pluss::Series &x) {  // density and pressure of the Sod problem with the diaphragm at 0.5
    const auto left = x.lt(0.5).to(f64);
    return std::make_pair(left.mul(0.875).add(0.125), left.mul(0.9).add(0.1));
  };
  const auto grid = make_grid(4, 1.0);
  const auto zero = pluss::series::zeros({1, 4}, f64);
  try {
    gas::make(SeriesQuantity<gas::Density>::from_si(pluss::series::full({4}, -1.0, f64)), SeriesQuantity<gas::MomDensity>::from_si(zero), SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::ones({4}, f64)), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    gas::make(SeriesQuantity<gas::Density>::from_si(pluss::series::ones({4}, f64)), SeriesQuantity<gas::MomDensity>::from_si(zero.add(2.0)), SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::ones({4}, f64)), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::make: every cell must have finite positive density and pressure
natsci::fluids::gas::make: every cell must have finite positive density and pressure
```
<!-- /example -->

## See Also

- [`gas::pressure`](pressure.md), [`gas::velocity`](velocity.md), [`gas::temperature`](temperature.md) read the primitive variables.
- [`gas::step`](step.md) advances the state.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="velocity.html">
    <span class="label">Next</span>
    <span class="title">velocity</span>
  </a>
</div>
<!-- apiref:nav:end -->
