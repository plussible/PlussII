# `gas::evolve`

[Back to Compressible gas dynamics](../gas.md)

A fixed number of time steps, with the whole trajectory.

## Signature

```cpp
gas::FlowPath gas::evolve(
    const gas::State& initial,
    const spatial::PeriodicGrid& grid,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> width,
    std::int64_t steps,
    const gas::Model& model = {},
    const gas::Options& options = {});

gas::FlowPath gas::evolve(
    const gas::State& initial,
    const spatial::BoxGrid& grid,
    const gas::Bounds& rules,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> width,
    std::int64_t steps,
    const gas::Model& model = {},
    const gas::Options& options = {});

gas::FlowPath gas::evolve(
    const gas::State& initial,
    const spatial::BoxGrid& grid,
    const gas::BoundFn& rules,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> width,
    std::int64_t steps,
    const gas::Model& model = {},
    const gas::Options& options = {});
```

## What It Does

Takes `steps` steps of equal `width` from `start` and keeps the state after each, the initial one first.

`gas::FlowPath` with fields:

| Field | Type | Meaning |
|---|---|---|
| `trajectory` | `common::Trajectory<common::Time>` | The times (`coordinate()`) and the states (`state()`, with the fields `density`, `momentum` and `energy`, each with the time in front). |
| `steps` | `std::int64_t` | The steps taken. |
| `flux_evaluations` | `std::int64_t` | The total evaluations of the flux. |

## Parameters

`initial`
: The state at `start`.

`grid`
: A `spatial::PeriodicGrid` or, where the signature has `rules`, a `spatial::BoxGrid`.

`rules`
: The `gas::Bounds` of a box grid, or a `gas::BoundFn` giving them as a function of time.

`start`
: The time of the initial state.

`width`
: The size of every step, within the stability limit while `enforce` is set.

`steps`
: The number of steps, zero or more; zero returns the initial state alone.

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

A `gas::FlowPath`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when the number of steps is negative (message `natsci::solve::march: steps must be non-negative`) (zero steps return the initial state alone), a step is refused, or the options are invalid.

## Practical Examples

### Example 1

The density wave for one period, {math}`1/100` s: it returns to where it started. The error is that of the scheme, and the fifth-order `Weno5` reconstruction has far less of it than the second-order `Minmod`. Mass and energy are conserved to rounding.

<!-- example: natsci/reference/gas/evolve_1.cpp -->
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
  const double period = length / speed;
  const double limit = flat(gas::step_limit(initial, grid).si_value())[0];
  const std::int64_t steps = static_cast<std::int64_t>(std::ceil(period / (0.9 * limit)));
  const auto width = ScalarQuantity<common::Time>::from_si(period / static_cast<double>(steps));
  for (const auto recon : {gas::Recon::Minmod, gas::Recon::Weno5}) {
    gas::Options options;
    options.recon = recon;
    const auto path = gas::evolve(initial, grid, seconds(0.0), width, steps, gas::Model{}, options);
    const auto rho = path.trajectory.state().get<gas::Density>("density").si_value();
    const auto last = rho.select(0, rho.size(0) - 1);
    out.writeln("steps =", path.steps, " largest density error after one period =", flat(last.sub(rho0).abs().amax())[0], " mass change =", flat(last.sum().sub(rho.select(0, 0).sum()))[0]);
  }
}
```

Output

```text
steps = 1639  largest density error after one period = 1.427813e-02  mass change = -2.842171e-14
steps = 1639  largest density error after one period = 3.098015e-06  mass change = 0.000000e+00
```
<!-- /example -->

### Example 2

The trajectory keeps every state: the density has the time in front of the 128 cells, and the times are those of the steps.

<!-- example: natsci/reference/gas/evolve_2.cpp -->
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

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  const auto limit = flat(gas::step_limit(initial, grid).si_value())[0];
  const auto width = ScalarQuantity<common::Time>::from_si(0.9 * limit);
  const auto path = gas::evolve(initial, grid, seconds(0.0), width, 5);
  out.writeln("density shape =", path.trajectory.state().get<gas::Density>("density").si_value().sizes(), " momentum shape =", path.trajectory.state().get<gas::MomDensity>("momentum").si_value().sizes());
  out.writeln("times / step =", flat(path.trajectory.coordinate().si_value().div(width.si_value())), " flux evaluations =", path.flux_evaluations);
}
```

Output

```text
density shape = [6, 128]  momentum shape = [6, 1, 128]
times / step = [0.000, 1.000, 2.000, 3.000, 4.000, 5.000]  flux evaluations = 10
```
<!-- /example -->

### Example 3

A closed tube: 20 steps of the Sod problem with HLLC, each at half of the limit of the initial state because the limit shrinks as the gas speeds up. The total mass stays the same and the pressure jump has begun to move the gas.

<!-- example: natsci/reference/gas/evolve_3.cpp -->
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
  const auto width = ScalarQuantity<common::Time>::from_si(0.5 * flat(gas::step_limit(tube, grid).si_value())[0]);
  gas::Options options;
  options.flux = gas::FluxScheme::Hllc;
  const auto path = gas::evolve(tube, grid, closed, seconds(0.0), width, 20, gas::Model{}, options);
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value();
  out.writeln("density shape =", rho.sizes(), " mass change =", flat(rho.select(0, 20).sum().sub(rho.select(0, 0).sum()))[0]);
}
```

Output

```text
density shape = [21, 400]  mass change = 0.000000e+00
```
<!-- /example -->

### Example 4

A negative number of steps is rejected.

<!-- example: natsci/reference/gas/evolve_4.cpp -->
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
  const auto limit = flat(gas::step_limit(initial, grid).si_value())[0];
  const auto width = ScalarQuantity<common::Time>::from_si(0.9 * limit);
  try {
    gas::evolve(initial, grid, seconds(0.0), width, -1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::solve::march: steps must be non-negative
```
<!-- /example -->

## See Also

- [`gas::step`](step.md) is one step.
- [`gas::evolve_to`](evolve_to.md) runs to a time with the step chosen.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="step.html">
    <span class="label">Previous</span>
    <span class="title">step</span>
  </a>
  <a class="next-link" href="evolve_to.html">
    <span class="label">Next</span>
    <span class="title">evolve_to</span>
  </a>
</div>
<!-- apiref:nav:end -->
