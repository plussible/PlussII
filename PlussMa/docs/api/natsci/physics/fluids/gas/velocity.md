# `gas::velocity`

[Back to Compressible gas dynamics](../gas.md)

The velocity of the gas in every cell.

## Signature

```cpp
common::SeriesQuantity<common::Speed> gas::velocity(
    const gas::State& state,
    const spatial::PeriodicGrid& grid);

common::SeriesQuantity<common::Speed> gas::velocity(
    const gas::State& state,
    const spatial::BoxGrid& grid);
```

## What It Does

The velocity {math}`\mathbf u = (\rho\mathbf u)/\rho`, the momentum density divided by the density, with one component per grid axis in front of the grid axes.

## Parameters

`state`
: The `gas::State` with the density, momentum density and total energy density of every cell.

`grid`
: A `spatial::PeriodicGrid` or, where the signature has `rules`, a `spatial::BoxGrid`.

## Returns

A `SeriesQuantity<Speed>` of shape `[..., components, grid axes]`, in m/s.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::`) when the state does not fit the grid.

## Practical Examples

### Example 1

A uniform stream of 100 m/s: the velocity read back is exactly the velocity put in.

<!-- example: natsci/reference/gas/velocity_1.cpp -->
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
  const auto grid = make_grid(6, 1.0);
  const auto s = build(grid, pluss::series::full({6}, 1.2, f64), pluss::series::full({6}, 100.0, f64), pluss::series::full({6}, 1e5, f64));
  out.writeln("velocity =", flat(gas::velocity(s, grid).si_value()));
}
```

Output

```text
velocity = [100.00, 100.00, 100.00, 100.00, 100.00, 100.00]
```
<!-- /example -->

### Example 2

A velocity that varies: {math}`u = 50\sin(2\pi x)` on 8 cells over a unit length, read back from the momentum.

<!-- example: natsci/reference/gas/velocity_2.cpp -->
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
  const auto grid = make_grid(8, 1.0);
  const auto u = centres(8, 1.0).mul(2.0 * std::numbers::pi).sin().mul(50.0);
  const auto s = build(grid, pluss::series::full({8}, 1.2, f64), u, pluss::series::full({8}, 1e5, f64));
  out.writeln("velocity =", flat(gas::velocity(s, grid).si_value()));
  out.writeln("difference from the input =", flat(gas::velocity(s, grid).si_value().select(0, 0).sub(u).abs().amax())[0]);
}
```

Output

```text
velocity = [1.9134e+01, 4.6194e+01, 4.6194e+01, 1.9134e+01, -1.9134e+01, -4.6194e+01, -4.6194e+01, -1.9134e+01]
difference from the input = 0.0000e+00
```
<!-- /example -->

### Example 3

A two-dimensional state: the velocity has a component for each axis, here (30, -40) m/s in every cell, so the speed is 50 m/s.

<!-- example: natsci/reference/gas/velocity_3.cpp -->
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
  const auto h = ScalarQuantity<common::Length>::from_si(0.25);
  const auto grid = spatial::make_periodic_grid({4, 4}, {h, h});
  const auto rho = pluss::series::full({4, 4}, 2.0, f64);
  const auto mom = pluss::series::full({4, 4}, 60.0, f64).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::full({4, 4}, -80.0, f64).unsqueeze(0)}, 0);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(mom), SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({4, 4}, 1e5, f64)), grid);
  const auto u = gas::velocity(s, grid).si_value();
  out.writeln("shape =", u.sizes(), " first cell =", flat(u.select(1, 0).select(1, 0)), " speed =", flat(u.square().sum(0, false).sqrt().amax())[0]);
}
```

Output

```text
shape = [2, 4, 4]  first cell = [30.000, -40.000]  speed = 50.000
```
<!-- /example -->

## See Also

- [`gas::make`](make.md) builds the state.
- [`gas::sound`](sound.md) is the speed of sound to compare it with.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make.html">
    <span class="label">Previous</span>
    <span class="title">make</span>
  </a>
  <a class="next-link" href="pressure.html">
    <span class="label">Next</span>
    <span class="title">pressure</span>
  </a>
</div>
<!-- apiref:nav:end -->
