# `gas::step`

[Back to Compressible gas dynamics](../gas.md)

One time step of the compressible equations.

## Signature

```cpp
gas::StepResult gas::step(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    common::ScalarQuantity<common::Time> width,
    const gas::Model& model = {},
    const gas::Options& options = {});

gas::StepResult gas::step(
    const gas::State& state,
    const spatial::BoxGrid& grid,
    const gas::Bounds& rules,
    common::ScalarQuantity<common::Time> width,
    const gas::Model& model = {},
    const gas::Options& options = {});

gas::StepResult gas::step(
    const gas::State& state,
    const spatial::BoxGrid& grid,
    const gas::BoundFn& rules,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> width,
    const gas::Model& model = {},
    const gas::Options& options = {});
```

## What It Does

Advances the gas by one step of `width`: it evaluates [`gas::rate`](rate.md) in the stages of the chosen scheme. The step is checked against the stability limit of [`gas::limits`](limits.md) unless `enforce` is switched off. Where a stage would produce a density or pressure below its floor, the step falls back to the first-order scheme for that stage, so the new state is always valid. The conserved quantities of a periodic box (mass, momentum and energy) are kept to rounding. A `gas::BoundFn` gives rules that depend on the time, which is why the version that takes one also takes the `start` time.

`gas::StepResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `state` | `gas::State` | The state after the step. |
| `limit` | `SeriesQuantity<Time>` | The stability limit that applied, per flow of the batch. |
| `flux_evaluations` | `std::int64_t` | The number of evaluations of the flux. |

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

`grid`
: A `spatial::PeriodicGrid` or, where the signature has `rules`, a `spatial::BoxGrid`.

`rules`
: The `gas::Bounds` of a box grid, or a `gas::BoundFn` that returns them for a given time.

`start`
: The time at the start of the step, passed to a `gas::BoundFn`.

`width`
: The step, positive; not above the limit while `options.enforce` is `true`.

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
| `sutherland` | `std::optional<gas::SutherlandLaw>` | none | A temperature-dependent viscosity and conductivity that replace `transport`, see [`gas::transport`](transport.md). |

## Returns

A `gas::StepResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when the width is not positive and finite, it exceeds the limit while `enforce` is set, the options are invalid, a boundary function is empty, or the new state is not valid.

## Practical Examples

### Example 1

One step of the density wave at 90% of the limit: the total mass and energy are the same to rounding, and the wave has moved by {math}`u\,\Delta t`.

<!-- example: natsci/reference/gas/step_1.cpp -->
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

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  const auto limit = flat(gas::step_limit(initial, grid).si_value())[0];
  const auto width = ScalarQuantity<common::Time>::from_si(0.9 * limit);
  const auto r = gas::step(initial, grid, width);
  const auto exact = x.sub(2.0 * std::numbers::pi * speed * width.si_value() / length).sin().mul(0.2).add(1.0);
  out.writeln("step =", width.si_value(), " flux evaluations =", r.flux_evaluations);
  out.writeln("mass change =", flat(r.state.density().si_value().sum().sub(initial.density().si_value().sum()))[0], " energy change =", flat(r.state.energy().si_value().sum().sub(initial.energy().si_value().sum()))[0]);
  out.writeln("largest difference of the density from the exact =", flat(r.state.density().si_value().sub(exact).abs().amax())[0]);
}
```

Output

```text
step = 6.104525e-06  flux evaluations = 2
mass change = 0.000000e+00  energy change = 0.000000e+00
largest difference of the density from the exact = 5.393202e-05
```
<!-- /example -->

### Example 2

The three schemes on one step: the number of flux evaluations is one, two and three.

<!-- example: natsci/reference/gas/step_2.cpp -->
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

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  const auto limit = flat(gas::step_limit(initial, grid).si_value())[0];
  const auto width = ScalarQuantity<common::Time>::from_si(0.9 * limit);
  for (const auto rule : {gas::Rule::Euler, gas::Rule::Rk2, gas::Rule::Rk3}) {
    gas::Options options;
    options.rule = rule;
    const auto r = gas::step(initial, grid, width, gas::Model{}, options);
    out.writeln("rule", static_cast<int>(rule), " flux evaluations =", r.flux_evaluations);
  }
}
```

Output

```text
rule 0  flux evaluations = 1
rule 1  flux evaluations = 2
rule 2  flux evaluations = 3
```
<!-- /example -->

### Example 3

A closed tube with a shock: the Sod problem in a tube with slip walls at both ends. One step conserves the total mass and energy and starts to move the gas.

<!-- example: natsci/reference/gas/step_3.cpp -->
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

  // the Sod shock tube in a closed tube: diaphragm at x = 0.5, (rho, u, p) = (1, 0, 1) on the left and (0.125, 0, 0.1) on the right
  const std::int64_t n = 400;
  const auto grid = make_box(n, 1.0);
  const auto x = centres(n, 1.0);
  const auto [rho_sod, p_sod] = sod_row(x);
  const auto tube = build(grid, rho_sod, pluss::series::zeros({n}, f64), p_sod);
  const auto closed = gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0))});
  const auto at = [&](const pluss::Series &field, double position) {  // the value in the cell nearest a position
    const auto d = x.sub(position).abs();
    return flat(field.mul(d.eq(d.amin()).to(f64)).sum())[0];
  };
  const auto width = ScalarQuantity<common::Time>::from_si(0.9 * flat(gas::step_limit(tube, grid).si_value())[0]);
  gas::Options options;
  options.flux = gas::FluxScheme::Hllc;
  const auto r = gas::step(tube, grid, closed, width, gas::Model{}, options);
  out.writeln("mass change =", flat(r.state.density().si_value().sum().sub(tube.density().si_value().sum()))[0], " energy change =", flat(r.state.energy().si_value().sum().sub(tube.energy().si_value().sum()))[0]);
  out.writeln("largest velocity after the step =", flat(gas::velocity(r.state, grid).si_value().abs().amax())[0]);
}
```

Output

```text
mass change = 0.000000e+00  energy change = 0.000000e+00
largest velocity after the step = 5.369699e-01
```
<!-- /example -->

### Example 4

A boundary function: the rules are asked for at the time of each step. Here the function returns the same walls whatever the time, so the result is the same as with fixed rules.

<!-- example: natsci/reference/gas/step_4.cpp -->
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

  // the Sod shock tube in a closed tube: diaphragm at x = 0.5, (rho, u, p) = (1, 0, 1) on the left and (0.125, 0, 0.1) on the right
  const std::int64_t n = 400;
  const auto grid = make_box(n, 1.0);
  const auto x = centres(n, 1.0);
  const auto [rho_sod, p_sod] = sod_row(x);
  const auto tube = build(grid, rho_sod, pluss::series::zeros({n}, f64), p_sod);
  const auto closed = gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0))});
  const auto at = [&](const pluss::Series &field, double position) {  // the value in the cell nearest a position
    const auto d = x.sub(position).abs();
    return flat(field.mul(d.eq(d.amin()).to(f64)).sum())[0];
  };
  const auto width = ScalarQuantity<common::Time>::from_si(0.9 * flat(gas::step_limit(tube, grid).si_value())[0]);
  const gas::BoundFn rules = [&](ScalarQuantity<common::Time>) { return closed; };
  const auto a = gas::step(tube, grid, closed, width);
  const auto b = gas::step(tube, grid, rules, seconds(0.0), width);
  out.writeln("largest difference =", flat(a.state.density().si_value().sub(b.state.density().si_value()).abs().amax())[0]);
}
```

Output

```text
largest difference = 0.000e+00
```
<!-- /example -->

### Example 5

A width above the stability limit is refused.

<!-- example: natsci/reference/gas/step_5.cpp -->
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

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  try {
    gas::step(initial, grid, seconds(1.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::step: width exceeds the acoustic or diffusion stability limit
```
<!-- /example -->

## See Also

- [`gas::evolve`](evolve.md) takes many steps.
- [`gas::step_limit`](step_limit.md) gives the largest width.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="step_limit.html">
    <span class="label">Previous</span>
    <span class="title">step_limit</span>
  </a>
  <a class="next-link" href="evolve.html">
    <span class="label">Next</span>
    <span class="title">evolve</span>
  </a>
</div>
<!-- apiref:nav:end -->
