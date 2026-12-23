# `gas::heat_flux`

[Back to Compressible gas dynamics](../gas.md)

The conductive heat flux of the gas.

## Signature

```cpp
common::SeriesQuantity<gas::HeatFlux> gas::heat_flux(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model,
    const gas::Transport& transport);

common::SeriesQuantity<gas::HeatFlux> gas::heat_flux(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model,
    const gas::TransportField& transport);
```

## What It Does

Fourier's heat flux {math}`\mathbf q = -k\nabla T`: heat flows from hot to cold at a rate proportional to the temperature gradient and the conductivity {math}`k`, with one component per grid axis.

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

`grid`
: A `spatial::PeriodicGrid`.

`model`
: `gas::Model` with fields:

`transport`
: A `gas::Transport` (its `heat` is used) or a `gas::TransportField` with one conductivity per cell.

## Returns

A `SeriesQuantity<gas::HeatFlux>` of shape `[..., components, grid axes]`, in W per square metre.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when a coefficient is negative or not finite, or a field does not match the state.

## Practical Examples

### Example 1

A temperature wave {math}`T = 300 + 20\sin(2\pi x)` at constant pressure: the flux is {math}`-40\pi k\cos(2\pi x)`.

<!-- example: natsci/reference/gas/heat_flux_1.cpp -->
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
  const std::int64_t n = 64;
  const auto grid = make_grid(n, 1.0);
  const auto x = centres(n, 1.0).mul(2.0 * std::numbers::pi);
  const auto t = x.sin().mul(20.0).add(300.0);
  const auto s = build(grid, pluss::series::full({n}, 101325.0, f64).div(t.mul(287.052874)), pluss::series::zeros({n}, f64), pluss::series::full({n}, 101325.0, f64));
  gas::Transport transport;
  transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(0.025);
  const auto q = gas::heat_flux(s, grid, gas::Model{}, transport).si_value().select(0, 0);
  const auto exact = x.cos().mul(-40.0 * std::numbers::pi * 0.025);
  out.writeln("largest difference from -k dT/dx =", flat(q.sub(exact).abs().amax())[0], " of", flat(exact.abs().amax())[0]);
}
```

Output

```text
largest difference from -k dT/dx = 5.0381e-03  of 3.1378e+00
```
<!-- /example -->

### Example 2

A conductivity that varies with the temperature, from Sutherland's law: the flux follows the local conductivity.

<!-- example: natsci/reference/gas/heat_flux_2.cpp -->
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
  const std::int64_t n = 64;
  const auto grid = make_grid(n, 1.0);
  const auto x = centres(n, 1.0).mul(2.0 * std::numbers::pi);
  const auto t = x.sin().mul(100.0).add(300.0);
  const auto s = build(grid, pluss::series::full({n}, 101325.0, f64).div(t.mul(287.052874)), pluss::series::zeros({n}, f64), pluss::series::full({n}, 101325.0, f64));
  const auto field = gas::transport(s, grid, gas::Model{}, gas::SutherlandLaw{});
  const auto q = gas::heat_flux(s, grid, gas::Model{}, field).si_value().select(0, 0);
  const auto exact = x.cos().mul(-200.0 * std::numbers::pi).mul(field.heat.si_value());
  out.writeln("largest difference from -k(T) dT/dx =", flat(q.sub(exact).abs().amax())[0], " of", flat(exact.abs().amax())[0]);
}
```

Output

```text
largest difference from -k(T) dT/dx = 2.7123e-02  of 1.6893e+01
```
<!-- /example -->

### Example 3

A uniform temperature has no heat flux, whatever the conductivity.

<!-- example: natsci/reference/gas/heat_flux_3.cpp -->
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
  const auto grid = make_grid(16, 1.0);
  const auto s = build(grid, pluss::series::full({16}, 1.2, f64), pluss::series::zeros({16}, f64), pluss::series::full({16}, 101325.0, f64));
  gas::Transport transport;
  transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(1000.0);
  out.writeln("largest flux =", flat(gas::heat_flux(s, grid, gas::Model{}, transport).si_value().abs().amax())[0]);
}
```

Output

```text
largest flux = 0.000e+00
```
<!-- /example -->

### Example 4

A negative conductivity is rejected.

<!-- example: natsci/reference/gas/heat_flux_4.cpp -->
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
  const auto grid = make_grid(8, 1.0);
  const auto s = build(grid, pluss::series::ones({8}, f64), pluss::series::zeros({8}, f64), pluss::series::ones({8}, f64));
  gas::Transport transport;
  transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(-1.0);
  try {
    gas::heat_flux(s, grid, gas::Model{}, transport);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::heat_flux: transport coefficients must be finite and non-negative
```
<!-- /example -->

## See Also

- [`gas::temperature`](temperature.md) is the field whose gradient it uses.
- [`gas::transport`](transport.md) gives the conductivity of a real gas.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stress.html">
    <span class="label">Previous</span>
    <span class="title">stress</span>
  </a>
  <a class="next-link" href="rate.html">
    <span class="label">Next</span>
    <span class="title">rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
