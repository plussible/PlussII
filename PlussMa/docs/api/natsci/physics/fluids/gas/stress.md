# `gas::stress`

[Back to Compressible gas dynamics](../gas.md)

The viscous stress tensor of the gas.

## Signature

```cpp
common::SeriesQuantity<common::Pressure> gas::stress(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Transport& transport);

common::SeriesQuantity<common::Pressure> gas::stress(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::TransportField& transport);
```

## What It Does

The Newtonian stress {math}`\tau_{ij} = \mu(\partial_i u_j + \partial_j u_i) + (\zeta - \tfrac23\mu)\,\delta_{ij}\,\nabla\cdot\mathbf u`, with the shear viscosity {math}`\mu` and the bulk viscosity {math}`\zeta`. The Stokes term {math}`-\tfrac23\mu\nabla\cdot\mathbf u` is applied by the function, so `bulk` is the physical bulk viscosity. In a flow that is divergence-free only the shear part remains.

`gas::Transport` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `shear` | `ScalarQuantity<gas::DynamicViscosity>` | 0 | The shear viscosity {math}`\mu`. |
| `bulk` | `ScalarQuantity<gas::DynamicViscosity>` | 0 | The bulk viscosity {math}`\zeta`. |
| `heat` | `ScalarQuantity<gas::ThermalConductivity>` | 0 | The conductivity {math}`k`, used by [`gas::heat_flux`](heat_flux.md) and by the energy equation. |

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

`grid`
: A `spatial::PeriodicGrid`.

`transport`
: A `gas::Transport` of constants, or a `gas::TransportField` with one value per cell from [`gas::transport`](transport.md).

## Returns

A `SeriesQuantity<Pressure>` of shape `[..., components, components, grid axes]`, in Pa.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when a coefficient is negative or not finite, or a field does not match the state.

## Practical Examples

### Example 1

A shear flow {math}`u = 10\sin(2\pi y)` in two dimensions: {math}`\tau_{xy} = \mu\,\partial u/\partial y = 20\pi\mu\cos(2\pi y)`.

<!-- example: natsci/reference/gas/stress_1.cpp -->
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
  const std::int64_t n = 32;
  const auto h = ScalarQuantity<common::Length>::from_si(1.0 / n);
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto y = pluss::series::arange(0, n, 1, f64).add(0.5).div(static_cast<double>(n)).reshape({1, n}).expand({n, n}, true);
  const auto u = y.mul(2.0 * std::numbers::pi).sin().mul(10.0);
  const auto rho = pluss::series::ones({n, n}, f64);
  const auto mom = u.unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros({n, n}, f64).unsqueeze(0)}, 0);
  const auto energy = pluss::series::full({n, n}, 1e5 / 0.4, f64).add(rho.mul(u).mul(u).mul(0.5));
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(mom), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  gas::Transport transport;
  transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.01);
  const auto tau = gas::stress(s, grid, transport).si_value();
  const auto exact = y.mul(2.0 * std::numbers::pi).cos().mul(20.0 * std::numbers::pi * 0.01);
  out.writeln("shape =", tau.sizes(), " largest difference of tau_xy from 20 pi mu cos(2 pi y) =", flat(tau.select(0, 0).select(0, 1).sub(exact).abs().amax())[0]);
  out.writeln("largest tau_xx =", flat(tau.select(0, 0).select(0, 0).abs().amax())[0]);
}
```

Output

```text
shape = [2, 2, 32, 32]  largest difference of tau_xy from 20 pi mu cos(2 pi y) = 4.010097e-03
largest tau_xx = 0.000000e+00
```
<!-- /example -->

### Example 2

A compression, {math}`u = 10\sin(2\pi x)`: the normal stress is {math}`(4\mu/3 + \zeta)\,\partial u/\partial x`, so the bulk viscosity adds to it.

<!-- example: natsci/reference/gas/stress_2.cpp -->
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
  const auto u = centres(n, 1.0).mul(2.0 * std::numbers::pi).sin().mul(10.0);
  const auto s = build(grid, pluss::series::ones({n}, f64), u, pluss::series::full({n}, 1e5, f64));
  gas::Transport transport;
  transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.01);
  transport.bulk = ScalarQuantity<gas::DynamicViscosity>::from_si(0.03);
  const auto tau = gas::stress(s, grid, transport).si_value().select(0, 0).select(0, 0);
  const auto exact = centres(n, 1.0).mul(2.0 * std::numbers::pi).cos().mul(20.0 * std::numbers::pi * (4.0 / 3.0 * 0.01 + 0.03));
  out.writeln("largest difference from (4 mu / 3 + zeta) du/dx =", flat(tau.sub(exact).abs().amax())[0], " of", flat(exact.amax())[0]);
}
```

Output

```text
largest difference from (4 mu / 3 + zeta) du/dx = 4.3663e-03  of 2.7194e+00
```
<!-- /example -->

### Example 3

A field of coefficients from Sutherland's law, in the same shear flow, gives a stress that follows the local viscosity.

<!-- example: natsci/reference/gas/stress_3.cpp -->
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
  const auto u = centres(n, 1.0).mul(2.0 * std::numbers::pi).sin().mul(10.0);
  const auto s = build(grid, pluss::series::ones({n}, f64), u, pluss::series::full({n}, 1e5, f64));
  const auto field = gas::transport(s, grid, gas::Model{}, gas::SutherlandLaw{});
  const auto tau = gas::stress(s, grid, field).si_value().select(0, 0).select(0, 0);
  const auto exact = centres(n, 1.0).mul(2.0 * std::numbers::pi).cos().mul(20.0 * std::numbers::pi * 4.0 / 3.0).mul(field.shear.si_value());
  out.writeln("largest difference from (4/3) mu(T) du/dx =", flat(tau.sub(exact).abs().amax())[0], " of", flat(exact.abs().amax())[0]);
}
```

Output

```text
largest difference from (4/3) mu(T) du/dx = 2.7761e-06  of 1.7290e-03
```
<!-- /example -->

### Example 4

A negative viscosity is rejected.

<!-- example: natsci/reference/gas/stress_4.cpp -->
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
  transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(-1.0);
  try {
    gas::stress(s, grid, transport);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::stress: transport coefficients must be finite and non-negative
```
<!-- /example -->

## See Also

- [`gas::transport`](transport.md) makes a field of coefficients.
- [`gas::heat_flux`](heat_flux.md) is the heat counterpart.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transport.html">
    <span class="label">Previous</span>
    <span class="title">transport</span>
  </a>
  <a class="next-link" href="heat_flux.html">
    <span class="label">Next</span>
    <span class="title">heat_flux</span>
  </a>
</div>
<!-- apiref:nav:end -->
