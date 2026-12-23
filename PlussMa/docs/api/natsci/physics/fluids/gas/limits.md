# `gas::limits`

[Back to Compressible gas dynamics](../gas.md)

The stability limits of a time step.

## Signature

```cpp
gas::Limits gas::limits(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model = {},
    const gas::Transport& transport = {},
    double courant = 0.45,
    double diffusion = 0.5);

gas::Limits gas::limits(
    const gas::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model,
    const gas::SutherlandLaw& law,
    double courant = 0.45,
    double diffusion = 0.5);
```

## What It Does

The two limits on the explicit step: the acoustic limit, from the distance a pressure wave travels across a cell, {math}`\text{courant}\;h/\sum_a(|u_a| + c)`, and the diffusion limit, from how fast viscosity and conduction spread across a cell. The step must be below the smaller of them. For an inviscid flow the diffusion limit is infinite.

`gas::Limits` with fields:

| Field | Type | Meaning |
|---|---|---|
| `acoustic` | `SeriesQuantity<Time>` | The acoustic limit, per flow of the batch. |
| `diffusion` | `SeriesQuantity<Time>` | The diffusion limit. |
| `allowed` | `SeriesQuantity<Time>` | The smaller of the two. |

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

`grid`
: A `spatial::PeriodicGrid`.

`model`
: `gas::Model` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `gamma` | `double` | `1.4` | The ratio of specific heats; it must exceed 1. Use 5/3 for a monatomic gas. |
| `rho_floor` | `double` | `1e-12` | The smallest density that counts as valid. |
| `p_floor` | `double` | `1e-12` | The smallest pressure that counts as valid. |
| `gas_constant` | `ScalarQuantity<gas::SpecificGasConstant>` | 287.052874 J/(kg K) | The specific gas constant {math}`R` of the gas, which sets the temperature; the default is dry air. |

`transport`
: The `gas::Transport` of constants, whose viscosities and conductivity set the diffusion limit.

`law`
: A `gas::SutherlandLaw` for a temperature-dependent gas.

`courant`
: The fraction of the acoustic limit, in (0, 1]. Lower it for a safer step.

`diffusion`
: The fraction of the diffusion limit, in (0, 0.5].

## Returns

A `gas::Limits`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when `courant` is not in (0, 1], `diffusion` is not in (0, 0.5], or a coefficient is invalid.

## Practical Examples

### Example 1

Air at rest, 128 cells over 1 m: the acoustic limit is {math}`0.45\,h/c`.

<!-- example: natsci/reference/gas/limits_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(8));
  const auto grid = make_grid(128, 1.0);
  const auto s = build(grid, pluss::series::full({128}, 1.225, f64), pluss::series::zeros({128}, f64), pluss::series::full({128}, 101325.0, f64));
  const auto l = gas::limits(s, grid);
  out.writeln("acoustic =", flat(l.acoustic.si_value()), " 0.45 h / c =", 0.45 / 128.0 / std::sqrt(1.4 * 101325.0 / 1.225));
  out.writeln("diffusion =", flat(l.diffusion.si_value()), " allowed =", flat(l.allowed.si_value()));
}
```

Output

```text
acoustic = [1.03311404e-05]  0.45 h / c = 1.03311404e-05
diffusion = [inf]  allowed = [1.03311404e-05]
```
<!-- /example -->

### Example 2

A stream adds to the wave speed: at 340 m/s the limit is about half what it is at rest.

<!-- example: natsci/reference/gas/limits_2.cpp -->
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
  const auto grid = make_grid(128, 1.0);
  const auto at_rest = build(grid, pluss::series::full({128}, 1.225, f64), pluss::series::zeros({128}, f64), pluss::series::full({128}, 101325.0, f64));
  const auto moving = build(grid, pluss::series::full({128}, 1.225, f64), pluss::series::full({128}, 340.3, f64), pluss::series::full({128}, 101325.0, f64));
  out.writeln("ratio =", flat(gas::limits(at_rest, grid).acoustic.si_value().div(gas::limits(moving, grid).acoustic.si_value()))[0], " (1 + 340.3/340.3 = 2)");
}
```

Output

```text
ratio = 2.000  (1 + 340.3/340.3 = 2)
```
<!-- /example -->

### Example 3

A viscosity brings in the diffusion limit, which falls with the square of the cell size: halving the cell quarters it.

<!-- example: natsci/reference/gas/limits_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(8));
  gas::Transport transport;
  transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(1.0);
  transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(1.0);
  for (const std::int64_t n : {64, 128, 256}) {
    const auto grid = make_grid(n, 1.0);
    const auto s = build(grid, pluss::series::full({n}, 1.225, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 101325.0, f64));
    const auto l = gas::limits(s, grid, gas::Model{}, transport);
    out.writeln("n =", n, " acoustic =", flat(l.acoustic.si_value()), " diffusion =", flat(l.diffusion.si_value()));
  }
}
```

Output

```text
n = 64  acoustic = [2.06622808e-05]  diffusion = [1.12152100e-04]
n = 128  acoustic = [1.03311404e-05]  diffusion = [2.80380249e-05]
n = 256  acoustic = [5.16557021e-06]  diffusion = [7.00950623e-06]
```
<!-- /example -->

### Example 4

The limits of a real gas whose viscosity follows Sutherland's law.

<!-- example: natsci/reference/gas/limits_4.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(8));
  const auto grid = make_grid(64, 1.0);
  const auto s = build(grid, pluss::series::full({64}, 1.225, f64), pluss::series::zeros({64}, f64), pluss::series::full({64}, 101325.0, f64));
  const auto l = gas::limits(s, grid, gas::Model{}, gas::SutherlandLaw{});
  out.writeln("acoustic =", flat(l.acoustic.si_value()), " diffusion =", flat(l.diffusion.si_value()));
}
```

Output

```text
acoustic = [2.06622808e-05]  diffusion = [4.23832125e+00]
```
<!-- /example -->

### Example 5

A courant number above 1 is rejected.

<!-- example: natsci/reference/gas/limits_5.cpp -->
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
  try {
    gas::limits(s, grid, gas::Model{}, gas::Transport{}, 1.5);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::limits: courant must be finite and in (0, 1]
```
<!-- /example -->

## See Also

- [`gas::step_limit`](step_limit.md) returns just the allowed step.
- [`gas::step`](step.md) checks its step against it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rate.html">
    <span class="label">Previous</span>
    <span class="title">rate</span>
  </a>
  <a class="next-link" href="step_limit.html">
    <span class="label">Next</span>
    <span class="title">step_limit</span>
  </a>
</div>
<!-- apiref:nav:end -->
