# `gas::rate`

[Back to Compressible gas dynamics](../gas.md)

The rate of change of the conserved fields.

## Signature

```cpp
gas::Rate gas::rate(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model = {},
    const gas::Options& options = {});

gas::Rate gas::rate(
    const gas::State& state,
    const spatial::BoxGrid& grid,
    const gas::Bounds& rules,
    const gas::Model& model = {},
    const gas::Options& options = {});
```

## What It Does

The right-hand side of the compressible equations, {math}`\partial_t U = -\nabla\cdot F(U) + \nabla\cdot F_v`: minus the divergence of the numerical flux between cells, plus the viscous and conductive terms when `options` carries transport coefficients. [`gas::step`](step.md) integrates it. Call it to test a state, to check conservation or to build your own scheme.

`gas::Rate` with fields:

| Field | Type | Meaning |
|---|---|---|
| `density` | `SeriesQuantity<gas::DensityRate>` | {math}`\partial_t\rho`. |
| `momentum` | `SeriesQuantity<gas::MomRate>` | {math}`\partial_t(\rho\mathbf u)`. |
| `energy` | `SeriesQuantity<gas::EnergyRate>` | {math}`\partial_t E`. |

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

`grid`
: A `spatial::PeriodicGrid` or, where the signature has `rules`, a `spatial::BoxGrid`.

`rules`
: The `gas::Bounds` of a box grid, from [`gas::bounds`](../gasbounds/bounds.md).

`model`
: `gas::Model` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `gamma` | `double` | `1.4` | The ratio of specific heats; it must exceed 1. Use 5/3 for a monatomic gas. |
| `rho_floor` | `double` | `1e-12` | The smallest density that counts as valid. |
| `p_floor` | `double` | `1e-12` | The smallest pressure that counts as valid. |
| `gas_constant` | `ScalarQuantity<gas::SpecificGasConstant>` | 287.052874 J/(kg K) | The specific gas constant {math}`R` of the gas, which sets the temperature; the default is dry air. |

`options`
: `gas::Options` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `rule` | `gas::Rule` | `Rk2` | The time scheme: `Euler`, `Rk2` or `Rk3`, of first, second and third order. |
| `recon` | `gas::Recon` | `Minmod` | How the states at the faces of a cell are found: `Cell` (the cell value, first order), `Minmod`, `Mc` or `VanLeer` (limited slopes, second order, from the most to the least diffusive of the three) or `Weno5` (fifth order in smooth flow). |
| `courant` | `double` | `0.45` | The fraction of the acoustic limit that a step may use; in (0, 1]. |
| `enforce` | `bool` | `true` | `true` refuses a step above the stability limit. |
| `diffusion` | `double` | `0.5` | The fraction of the diffusion limit that a step may use; in (0, 0.5]. |
| `transport` | `gas::Transport` | zero | The constant shear viscosity `shear`, bulk viscosity `bulk` and conductivity `heat`; all zero is the inviscid Euler flow. |
| `flux` | `gas::FluxScheme` | `Rusanov` | The numerical flux: `Rusanov` (the most diffusive and robust), `Hllc` (resolves contacts) or `Roe` (resolves contacts and shears, with the entropy fix of `roe`). |
| `roe` | `gas::RoePolicy` | defaults | The settings of the `Roe` flux: `entropy` (the strength of the entropy fix, 0.05), `mach` (`Classic` or `Rieper` low-Mach correction), `mach_floor` (0.05) and `shock` (`Off` or `HFix`, a fix against carbuncles). |
| `sutherland` | `std::optional<gas::SutherlandLaw>` | none | A temperature-dependent viscosity and conductivity that replace `transport`, see [`gas::transport`](transport.md). | Here `recon`, `flux`, `roe`, `transport` and `sutherland` apply.

## Returns

A `gas::Rate`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when the model or the options are invalid, or the state is not valid.

## Practical Examples

### Example 1

A uniform state has no gradients, so nothing changes: every rate is rounding error.

<!-- example: natsci/reference/gas/rate_1.cpp -->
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
  const auto grid = make_grid(32, 1.0);
  const auto s = build(grid, pluss::series::full({32}, 1.2, f64), pluss::series::full({32}, 50.0, f64), pluss::series::full({32}, 1e5, f64));
  const auto r = gas::rate(s, grid);
  out.writeln("largest density rate =", flat(r.density.si_value().abs().amax())[0], " momentum =", flat(r.momentum.si_value().abs().amax())[0], " energy =", flat(r.energy.si_value().abs().amax())[0]);
}
```

Output

```text
largest density rate = 0.000e+00  momentum = 0.000e+00  energy = 0.000e+00
```
<!-- /example -->

### Example 2

A density wave carried at 100 m/s: the density rate is {math}`-u\,\partial_x\rho = -40\pi\cos(2\pi x)`. The error of each reconstruction, from the first-order `Cell` to the fifth-order `Weno5`, shows its order.

<!-- example: natsci/reference/gas/rate_2.cpp -->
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

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  const auto exact = x.cos().mul(-speed * 0.2 * 2.0 * std::numbers::pi);
  const std::vector<std::pair<const char *, gas::Recon>> recons = {{"Cell", gas::Recon::Cell}, {"Minmod", gas::Recon::Minmod}, {"Mc", gas::Recon::Mc}, {"VanLeer", gas::Recon::VanLeer}, {"Weno5", gas::Recon::Weno5}};
  for (const auto &[name, recon] : recons) {
    gas::Options options;
    options.recon = recon;
    const auto r = gas::rate(initial, grid, gas::Model{}, options).density.si_value();
    out.writeln(name, " largest difference of the density rate from the exact =", flat(r.sub(exact).abs().amax())[0], " of", flat(exact.abs().amax())[0]);
  }
}
```

Output

```text
Cell  largest difference of the density rate from the exact = 1.5979e+01  of 1.2563e+02
Minmod  largest difference of the density rate from the exact = 9.5316e+00  of 1.2563e+02
Mc  largest difference of the density rate from the exact = 6.3156e+00  of 1.2563e+02
VanLeer  largest difference of the density rate from the exact = 7.3859e+00  of 1.2563e+02
Weno5  largest difference of the density rate from the exact = 2.8191e-05  of 1.2563e+02
```
<!-- /example -->

### Example 3

The three fluxes on the same wave and the `Mc` reconstruction: they differ in the dissipation they add: Rusanov has about twice the error of HLLC and Roe on this wave.

<!-- example: natsci/reference/gas/rate_3.cpp -->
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

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  const auto exact = x.cos().mul(-speed * 0.2 * 2.0 * std::numbers::pi);
  const std::vector<std::pair<const char *, gas::FluxScheme>> fluxes = {{"Rusanov", gas::FluxScheme::Rusanov}, {"Hllc", gas::FluxScheme::Hllc}, {"Roe", gas::FluxScheme::Roe}};
  for (const auto &[name, flux] : fluxes) {
    gas::Options options;
    options.recon = gas::Recon::Mc;
    options.flux = flux;
    const auto r = gas::rate(initial, grid, gas::Model{}, options).density.si_value();
    out.writeln(name, " largest difference =", flat(r.sub(exact).abs().amax())[0]);
  }
}
```

Output

```text
Rusanov  largest difference = 6.3156e+00
Hllc  largest difference = 3.0839e+00
Roe  largest difference = 3.0839e+00
```
<!-- /example -->

### Example 4

Viscosity acts on a shear: with a shear viscosity the momentum rate of a sine velocity profile has the extra term {math}`(4\mu/3)\,\partial_{xx}u`, here {math}`-(4\mu/3)(2\pi)^2 u` for a velocity at rest in the mean.

<!-- example: natsci/reference/gas/rate_4.cpp -->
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
  const std::int64_t n = 128;
  const auto grid = make_grid(n, 1.0);
  const auto x = centres(n, 1.0).mul(2.0 * std::numbers::pi);
  const auto s = build(grid, pluss::series::ones({n}, f64), x.sin().mul(1.0), pluss::series::full({n}, 1e5, f64));
  gas::Options viscous;
  viscous.transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.01);
  const auto added = gas::rate(s, grid, gas::Model{}, viscous).momentum.si_value().sub(gas::rate(s, grid).momentum.si_value()).select(0, 0);
  const auto exact = x.sin().mul(-4.0 / 3.0 * 0.01 * 4.0 * std::numbers::pi * std::numbers::pi);
  out.writeln("largest difference of the viscous momentum rate from the exact =", flat(added.sub(exact).abs().amax())[0], " of", flat(exact.abs().amax())[0]);
}
```

Output

```text
largest difference of the viscous momentum rate from the exact = 4.2252e-04  of 5.2622e-01
```
<!-- /example -->

### Example 5

A box grid with slip walls at both ends: a gas at rest in a closed tube does not change, so the rates are zero.

<!-- example: natsci/reference/gas/rate_5.cpp -->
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
  const auto grid = make_box(16, 1.0);
  const auto s = build(grid, pluss::series::full({16}, 1.2, f64), pluss::series::zeros({16}, f64), pluss::series::full({16}, 1e5, f64));
  const auto rules = gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0))});
  const auto r = gas::rate(s, grid, rules);
  out.writeln("largest rate of any field =", flat(r.density.si_value().abs().amax())[0], flat(r.momentum.si_value().abs().amax())[0], flat(r.energy.si_value().abs().amax())[0]);
}
```

Output

```text
largest rate of any field = 0.000e+00 0.000e+00 0.000e+00
```
<!-- /example -->

### Example 6

A flux scheme with an invalid courant number is rejected.

<!-- example: natsci/reference/gas/rate_6.cpp -->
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
  gas::Options options;
  options.courant = 2.0;
  try {
    gas::rate(s, grid, gas::Model{}, options);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::rate: courant must be finite and in (0, 1]
```
<!-- /example -->

## See Also

- [`gas::step`](step.md) uses it.
- [`gas::limits`](limits.md) gives the step it allows.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="heat_flux.html">
    <span class="label">Previous</span>
    <span class="title">heat_flux</span>
  </a>
  <a class="next-link" href="limits.html">
    <span class="label">Next</span>
    <span class="title">limits</span>
  </a>
</div>
<!-- apiref:nav:end -->
