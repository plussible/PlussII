# `gas::transport`

[Back to Compressible gas dynamics](../gas.md)

The viscosity and conductivity of a gas from Sutherland's law.

## Signature

```cpp
gas::TransportField gas::transport(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model,
    const gas::SutherlandLaw& law);

gas::TransportField gas::transport(
    const gas::State& state,
    const spatial::BoxGrid& grid,
    const gas::Model& model,
    const gas::SutherlandLaw& law);
```

## What It Does

The shear viscosity, bulk viscosity and thermal conductivity in every cell for a gas whose viscosity depends on temperature, {math}`\mu(T) = \mu_0 (T/T_0)^{3/2} (T_0 + S)/(T + S)`. The conductivity follows from the Prandtl number, {math}`k = \mu c_p/\mathrm{Pr}` with {math}`c_p = \gamma R/(\gamma - 1)`, and the bulk viscosity is `bulk_ratio` times {math}`\mu`.

`gas::TransportField` with fields:

| Field | Type | Meaning |
|---|---|---|
| `shear` | `SeriesQuantity<gas::DynamicViscosity>` | {math}`\mu`, per cell. |
| `bulk` | `SeriesQuantity<gas::DynamicViscosity>` | The bulk viscosity {math}`\zeta`, per cell. |
| `heat` | `SeriesQuantity<gas::ThermalConductivity>` | The conductivity {math}`k`, per cell. |

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

`grid`
: A `spatial::PeriodicGrid` or, where the signature has `rules`, a `spatial::BoxGrid`.

`model`
: `gas::Model` with fields:

`law`
: `gas::SutherlandLaw` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `reference_viscosity` | `ScalarQuantity<gas::DynamicViscosity>` | 1.716e-5 Pa s | The viscosity {math}`\mu_0` at the reference temperature. |
| `reference_temperature` | `ScalarQuantity<Temperature>` | 273.15 K | The reference temperature {math}`T_0`. |
| `sutherland_temperature` | `ScalarQuantity<Temperature>` | 110.4 K | The Sutherland constant {math}`S`. |
| `prandtl` | `double` | `0.71` | The Prandtl number, which sets the conductivity from the viscosity. |
| `bulk_ratio` | `double` | `0` | The bulk viscosity as a multiple of the shear viscosity. |

## Returns

A `gas::TransportField`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when the model or the law is invalid (a non-positive reference value or Prandtl number) or the state is not valid.

## Practical Examples

### Example 1

Air at 288.15 K: the viscosity is 1.789e-5 Pa s and the conductivity 0.0253 W/(m K), the values of the standard atmosphere.

<!-- example: natsci/reference/gas/transport_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const auto grid = make_grid(4, 1.0);
  const double rho = 101325.0 / (287.052874 * 288.15);
  const auto s = build(grid, pluss::series::full({4}, rho, f64), pluss::series::zeros({4}, f64), pluss::series::full({4}, 101325.0, f64));
  const auto t = gas::transport(s, grid, gas::Model{}, gas::SutherlandLaw{});
  const double mu = 1.716e-5 * std::pow(288.15 / 273.15, 1.5) * (273.15 + 110.4) / (288.15 + 110.4);
  out.writeln("viscosity =", flat(t.shear.si_value().select(0, 0)), " formula =", mu);
  out.writeln("conductivity =", flat(t.heat.si_value().select(0, 0)), " mu cp / Pr =", mu * 1.4 * 287.052874 / 0.4 / 0.71);
}
```

Output

```text
viscosity = [1.789298e-05]  formula = 1.789298e-05
conductivity = [2.531944e-02]  mu cp / Pr = 2.531944e-02
```
<!-- /example -->

### Example 2

The viscosity rises with the temperature: three cells at 200, 300 and 600 K.

<!-- example: natsci/reference/gas/transport_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto grid = make_grid(3, 1.0);
  const auto t = pluss::series::make({200.0, 300.0, 600.0});
  const auto s = build(grid, pluss::series::full({3}, 101325.0, f64).div(t.mul(287.052874)), pluss::series::zeros({3}, f64), pluss::series::full({3}, 101325.0, f64));
  const auto f = gas::transport(s, grid, gas::Model{}, gas::SutherlandLaw{});
  out.writeln("viscosity =", flat(f.shear.si_value()));
}
```

Output

```text
viscosity = [1.3285e-05, 1.8459e-05, 3.0162e-05]
```
<!-- /example -->

### Example 3

A bulk viscosity of 0.6 of the shear viscosity and a Prandtl number of 1: the bulk viscosity is a fixed multiple, and the conductivity is {math}`\mu c_p`.

<!-- example: natsci/reference/gas/transport_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto grid = make_grid(4, 1.0);
  const auto s = build(grid, pluss::series::full({4}, 1.2, f64), pluss::series::zeros({4}, f64), pluss::series::full({4}, 101325.0, f64));
  gas::SutherlandLaw law;
  law.bulk_ratio = 0.6;
  law.prandtl = 1.0;
  const auto f = gas::transport(s, grid, gas::Model{}, law);
  out.writeln("bulk / shear =", flat(f.bulk.si_value().div(f.shear.si_value()).amax())[0], " conductivity / (viscosity cp) =", flat(f.heat.si_value().div(f.shear.si_value()).amax().div(1.4 * 287.052874 / 0.4))[0]);
}
```

Output

```text
bulk / shear = 0.6000  conductivity / (viscosity cp) = 1.0000
```
<!-- /example -->

### Example 4

A box grid gives the same field.

<!-- example: natsci/reference/gas/transport_4.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto grid = make_box(4, 1.0);
  const auto s = build(grid, pluss::series::full({4}, 1.2, f64), pluss::series::zeros({4}, f64), pluss::series::full({4}, 101325.0, f64));
  out.writeln("viscosity =", flat(gas::transport(s, grid, gas::Model{}, gas::SutherlandLaw{}).shear.si_value().select(0, 0)));
}
```

Output

```text
viscosity = [1.8181e-05]
```
<!-- /example -->

### Example 5

A Prandtl number that is not positive is rejected.

<!-- example: natsci/reference/gas/transport_5.cpp -->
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
  const auto s = build(grid, pluss::series::full({4}, 1.2, f64), pluss::series::zeros({4}, f64), pluss::series::full({4}, 101325.0, f64));
  gas::SutherlandLaw law;
  law.prandtl = 0.0;
  try {
    gas::transport(s, grid, gas::Model{}, law);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::transport: Sutherland parameters must be finite, with positive reference viscosity, temperature, and Prandtl number and non-negative Sutherland temperature and bulk ratio
```
<!-- /example -->

## See Also

- [`gas::stress`](stress.md) and [`gas::heat_flux`](heat_flux.md) take the field.
- [`gas::step`](step.md) applies the law through `options.sutherland`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="temperature.html">
    <span class="label">Previous</span>
    <span class="title">temperature</span>
  </a>
  <a class="next-link" href="stress.html">
    <span class="label">Next</span>
    <span class="title">stress</span>
  </a>
</div>
<!-- apiref:nav:end -->
