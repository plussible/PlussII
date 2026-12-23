# `gas::temperature`

[Back to Compressible gas dynamics](../gas.md)

The temperature of the gas in every cell.

## Signature

```cpp
common::SeriesQuantity<common::Temperature> gas::temperature(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model = {});

common::SeriesQuantity<common::Temperature> gas::temperature(
    const gas::State& state,
    const spatial::BoxGrid& grid,
    const gas::Model& model = {});
```

## What It Does

The temperature from the ideal gas law, {math}`T = p/(\rho R)` with the specific gas constant {math}`R` of the model. The default gas constant is that of dry air; change it in the model for another gas.

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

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

A `SeriesQuantity<Temperature>` with the shape of the density, in K.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when the model is invalid.

## Practical Examples

### Example 1

Air at 1.225 kg/m3 and 101325 Pa is at 288.2 K, the temperature of the standard atmosphere (288.15 K) to the rounding of the density.

<!-- example: natsci/reference/gas/temperature_1.cpp -->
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
  const auto grid = make_grid(4, 1.0);
  const auto s = build(grid, pluss::series::full({4}, 1.225, f64), pluss::series::zeros({4}, f64), pluss::series::full({4}, 101325.0, f64));
  out.writeln("temperature =", flat(gas::temperature(s, grid).si_value()), " p/(rho R) =", 101325.0 / (1.225 * 287.052874));
}
```

Output

```text
temperature = [288.150, 288.150, 288.150, 288.150]  p/(rho R) = 288.150
```
<!-- /example -->

### Example 2

Helium, with a gas constant of 2077 J/(kg K) and the ratio 5/3, at 0.1786 kg/m3 and 101325 Pa is near 273 K.

<!-- example: natsci/reference/gas/temperature_2.cpp -->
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
  const auto grid = make_grid(4, 1.0);
  gas::Model helium;
  helium.gamma = 5.0 / 3.0;
  helium.gas_constant = ScalarQuantity<gas::SpecificGasConstant>::from_si(2077.1);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(pluss::series::full({4}, 0.1786, f64)), SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({1, 4}, f64)),
                           SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({4}, 101325.0 * 1.5, f64)), grid, helium);
  out.writeln("temperature =", flat(gas::temperature(s, grid, helium).si_value()));
}
```

Output

```text
temperature = [273.14, 273.14, 273.14, 273.14]
```
<!-- /example -->

### Example 3

A box grid and a temperature profile: a gas with the density that makes {math}`T = 300 + 20\sin(2\pi x)` at constant pressure.

<!-- example: natsci/reference/gas/temperature_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = make_box(8, 1.0);
  const auto t = centres(8, 1.0).mul(2.0 * std::numbers::pi).sin().mul(20.0).add(300.0);
  const auto rho = pluss::series::full({8}, 101325.0, f64).div(t.mul(287.052874));
  const auto s = build(grid, rho, pluss::series::zeros({8}, f64), pluss::series::full({8}, 101325.0, f64));
  out.writeln("difference from the input =", flat(gas::temperature(s, grid).si_value().sub(t).abs().amax())[0]);
}
```

Output

```text
difference from the input = 0.000e+00
```
<!-- /example -->

## See Also

- [`gas::pressure`](pressure.md) is the pressure it is computed from.
- [`gas::heat_flux`](heat_flux.md) uses its gradient.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sound.html">
    <span class="label">Previous</span>
    <span class="title">sound</span>
  </a>
  <a class="next-link" href="transport.html">
    <span class="label">Next</span>
    <span class="title">transport</span>
  </a>
</div>
<!-- apiref:nav:end -->
