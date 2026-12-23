# `gas::evolve_to`

[Back to Compressible gas dynamics](../gas.md)

Time steps up to a stop time, with the step chosen by the stability limit.

## Signature

```cpp
gas::FlowPath gas::evolve_to(
    const gas::State& initial,
    const spatial::PeriodicGrid& grid,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const gas::Model& model = {},
    const gas::RunOptions& options = {});

gas::FlowPath gas::evolve_to(
    const gas::State& initial,
    const spatial::BoxGrid& grid,
    const gas::Bounds& rules,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const gas::Model& model = {},
    const gas::RunOptions& options = {});

gas::FlowPath gas::evolve_to(
    const gas::State& initial,
    const spatial::BoxGrid& grid,
    const gas::BoundFn& rules,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const gas::Model& model = {},
    const gas::RunOptions& options = {});
```

## What It Does

Marches from `start` to `stop`, taking each step as a fraction `safety` of the allowed step of the current state, so the step follows the flow as it speeds up or slows down, and shortening the last step to land on `stop`. Use it when you know how long to run. Returns the `gas::FlowPath` of [`gas::evolve`](evolve.md).

## Parameters

`initial`
: The state at `start`.

`grid`
: A `spatial::PeriodicGrid` or, where the signature has `rules`, a `spatial::BoxGrid`.

`rules`
: The `gas::Bounds` of a box grid, or a `gas::BoundFn`.

`start`, `stop`
: The initial and the final time; `stop` must be later.

`model`
: `gas::Model` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `gamma` | `double` | `1.4` | The ratio of specific heats; it must exceed 1. Use 5/3 for a monatomic gas. |
| `rho_floor` | `double` | `1e-12` | The smallest density that counts as valid. |
| `p_floor` | `double` | `1e-12` | The smallest pressure that counts as valid. |
| `gas_constant` | `ScalarQuantity<gas::SpecificGasConstant>` | 287.052874 J/(kg K) | The specific gas constant {math}`R` of the gas, which sets the temperature; the default is dry air. |

`options`
: `gas::RunOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `safety` | `double` | `0.9` | The fraction of the allowed step that is taken, in (0, 1]. |
| `min_step` | `ScalarQuantity<Time>` | 0 | The smallest step; a stable step below it is an error. |
| `max_step` | `ScalarQuantity<Time>` | infinity | The largest step. |
| `max_steps` | `std::int64_t` | `100000` | The most steps taken. |
| `step` | `gas::Options` | defaults | The scheme, reconstruction, flux and transport of each step, see [`gas::step`](step.md). |

## Returns

A `gas::FlowPath` whose last time is `stop`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when `stop` is not after `start`, the options are invalid, the stable step is below `min_step`, `max_steps` is reached first, or a step is refused.

## Practical Examples

### Example 1

The Sod shock tube to t = 0.2 with HLLC, 400 cells. In the exact solution the gas between the contact (x = 0.685) and the shock (x = 0.850) has density 0.26557, velocity 0.92745 and pressure 0.30313; the values at x = 0.77 are close.

<!-- example: natsci/reference/gas/evolve_to_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));

  // the Sod shock tube in a closed tube: diaphragm at x = 0.5, (rho, u, p) = (1, 0, 1) on the left and (0.125, 0, 0.1) on the right
  const std::int64_t n = 400;
  const auto grid = make_box(n, 1.0);
  const auto x = centres(n, 1.0);
  const auto [rho_sod, p_sod] = sod_row(x);
  const auto tube = build(grid, rho_sod, pluss::series::zeros({n}, f64), p_sod);
  const auto closed = gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0))});
  const auto at = [&](const pluss::Series &field, double position) {  // the value in the cell nearest a position
    const auto d = x.sub(position).abs();
    const auto pick = d.eq(d.amin()).to(f64);
    return flat(field.mul(pick).sum().div(pick.sum()))[0];
  };
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(tube, grid, closed, seconds(0.0), seconds(0.2), gas::Model{}, options);
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value();
  const auto energy = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value();
  const std::int64_t last = rho.size(0) - 1;
  const auto r = rho.select(0, last), m = mom.select(0, last).select(0, 0), e = energy.select(0, last);
  const auto u = m.div(r), p = e.sub(m.mul(u).mul(0.5)).mul(0.4);
  out.writeln("steps =", path.steps, " flux evaluations =", path.flux_evaluations);
  out.writeln("at x = 0.77: density =", at(r, 0.77), " velocity =", at(u, 0.77), " pressure =", at(p, 0.77));
  out.writeln("exact:       density = 0.26557  velocity = 0.92745  pressure = 0.30313");
}
```

Output

```text
steps = 434  flux evaluations = 868
at x = 0.77: density = 0.26554  velocity = 0.92742  pressure = 0.30310
exact:       density = 0.26557  velocity = 0.92745  pressure = 0.30313
```
<!-- /example -->

### Example 2

The density wave to 0.005 s, half a period: it has moved by half a wavelength, so the density is the initial one turned about the middle. The number of steps follows from the limit.

<!-- example: natsci/reference/gas/evolve_to_2.cpp -->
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
  const auto path = gas::evolve_to(initial, grid, seconds(0.0), seconds(0.005));
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto last = rho.select(0, rho.size(0) - 1);
  const auto exact = x.sub(std::numbers::pi).sin().mul(0.2).add(1.0);
  out.writeln("steps =", path.steps, " last time =", flat(path.trajectory.coordinate().si_value().select(0, rho.size(0) - 1))[0], " largest density error =", flat(last.sub(exact).abs().amax())[0]);
}
```

Output

```text
steps = 817  last time = 5.000000e-03  largest density error = 9.022362e-03
```
<!-- /example -->

### Example 3

A smaller safety factor takes more steps to the same time.

<!-- example: natsci/reference/gas/evolve_to_3.cpp -->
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

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  for (const double safety : {0.9, 0.45}) {
    gas::RunOptions options;
    options.safety = safety;
    const auto path = gas::evolve_to(initial, grid, seconds(0.0), seconds(0.001), gas::Model{}, options);
    out.writeln("safety =", safety, " steps =", path.steps);
  }
}
```

Output

```text
safety = 0.90  steps = 164
safety = 0.45  steps = 328
```
<!-- /example -->

### Example 4

A stop time that is not after the start is rejected.

<!-- example: natsci/reference/gas/evolve_to_4.cpp -->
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
    gas::evolve_to(initial, grid, seconds(1.0), seconds(0.5));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::solve::march_to: stop must be finite and greater than start
```
<!-- /example -->

## See Also

- [`gas::evolve`](evolve.md) takes a fixed number of steps.
- [`gas::step_limit`](step_limit.md) is the limit that sets the steps.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="evolve.html">
    <span class="label">Previous</span>
    <span class="title">evolve</span>
  </a>
</div>
<!-- apiref:nav:end -->
