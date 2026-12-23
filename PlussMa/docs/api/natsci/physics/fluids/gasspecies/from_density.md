# `species::from_density`

[Back to Compressible flow of a mixture](../gasspecies.md)

A mixture state from the gas state and the partial densities.

## Signature

```cpp
gas::species::State gas::species::from_density(
    const gas::State& flow,
    const common::SeriesQuantity<gas::Density>& partial_density,
    const spatial::PeriodicGrid& grid);
```

## What It Does

Joins a gas state to its composition when the composition is known as partial densities {math}`\rho_k` in kg/m³, for example from a calculation that works with them. The partial densities must add to the density of the gas in every cell, and none may be negative. [`gas::species::make`](make.md) is the same with mass fractions: {math}`\rho_k = \rho Y_k`.

## Parameters

`flow`
: The `gas::State` of the gas.

`partial_density`
: The partial density of every species in every cell, in kg/m³, with the species axis before the spatial axes. They must be finite and non-negative and add to the gas density in every cell (to 2e-12, or 2e-5 in single precision).

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

## Returns

A `gas::species::State`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::species`) when the species axis is missing, a lane does not match the gas density, a partial density is negative or not finite, or the partial densities do not add to the density.

## Practical Examples

### Example 1

Partial densities of 0.3 and 0.86 kg/m³ in a gas of density 1.16: the mass fractions are their ratios to it.

<!-- example: natsci/reference/gasspecies/from_density_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace species = pluss::subsp::natsci::physics::fluids::gas::species;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace species = gas::species;
  namespace transport = pluss::subsp::natsci::chemistry::transport;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic grid of n cells over the given length
  const auto make_grid = [](std::int64_t n, double length) {
    return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))});
  };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(0.4).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  // the mass fractions of a two-species mixture from the first one: the species axis comes first, then the cells
  const auto binary = [&](const pluss::Series &first) { return first.unsqueeze(0).unite(std::vector<pluss::Series>{first.neg().add(1.0).unsqueeze(0)}, 0); };
  // nitrogen and oxygen with their Lennard-Jones data, as the transport of a two-species mixture
  const auto air = [&](const pluss::Series &like) {
    std::vector<transport::SpeciesData> data(2);
    data[0] = {"N2", 1, 97.53, 3.621, 0.0, 4.0, 0.0280134};
    data[1] = {"O2", 1, 106.7, 3.458, 0.0, 3.8, 0.0319988};
    return transport::GasTransport(data, like);
  };
  // a density wave carried at 100 m/s by a uniform pressure of 1 bar, with the nitrogen fraction 0.5 + 0.3 sin(2 pi x)
  const std::int64_t cells = 64;
  const double speed = 100.0;
  const auto wave = [&](const auto &grid) {
    const auto x = centres(cells, 1.0).mul(2.0 * std::numbers::pi);
    const auto rho = pluss::series::full({cells}, 1.16, f64);
    const auto flow = build(grid, rho, pluss::series::full({cells}, speed, f64), pluss::series::full({cells}, 1e5, f64));
    return species::make(flow, binary(x.sin().mul(0.3).add(0.5)), grid);
  };
  // the mean of a quantity over the cells, and its largest departure from that mean
  const auto spread = [&](const pluss::Series &s) { return flat(s.amax().sub(s.amin()))[0]; };
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto grid = make_grid(8, 1.0);
  const auto flow = build(grid, pluss::series::full({8}, 1.16, f64), pluss::series::zeros({8}, f64), pluss::series::full({8}, 1e5, f64));
  const auto partial = pluss::series::make({0.3}).expand({8}, true).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::make({0.86}).expand({8}, true).unsqueeze(0)}, 0);
  const auto s = species::from_density(flow, SeriesQuantity<gas::Density>::from_si(partial), grid);
  out.writeln("fractions of cell 0 =", flat(species::mass_fractions(s, grid).select(1, 0)), " 0.3/1.16 =", 0.3 / 1.16);
}
```

Output

```text
fractions of cell 0 = [0.25862, 0.74138]  0.3/1.16 = 0.25862
```
<!-- /example -->

### Example 2

The same state from fractions and from partial densities: the two constructors give the same partial densities.

<!-- example: natsci/reference/gasspecies/from_density_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace species = pluss::subsp::natsci::physics::fluids::gas::species;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace species = gas::species;
  namespace transport = pluss::subsp::natsci::chemistry::transport;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic grid of n cells over the given length
  const auto make_grid = [](std::int64_t n, double length) {
    return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))});
  };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(0.4).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  // the mass fractions of a two-species mixture from the first one: the species axis comes first, then the cells
  const auto binary = [&](const pluss::Series &first) { return first.unsqueeze(0).unite(std::vector<pluss::Series>{first.neg().add(1.0).unsqueeze(0)}, 0); };
  // nitrogen and oxygen with their Lennard-Jones data, as the transport of a two-species mixture
  const auto air = [&](const pluss::Series &like) {
    std::vector<transport::SpeciesData> data(2);
    data[0] = {"N2", 1, 97.53, 3.621, 0.0, 4.0, 0.0280134};
    data[1] = {"O2", 1, 106.7, 3.458, 0.0, 3.8, 0.0319988};
    return transport::GasTransport(data, like);
  };
  // a density wave carried at 100 m/s by a uniform pressure of 1 bar, with the nitrogen fraction 0.5 + 0.3 sin(2 pi x)
  const std::int64_t cells = 64;
  const double speed = 100.0;
  const auto wave = [&](const auto &grid) {
    const auto x = centres(cells, 1.0).mul(2.0 * std::numbers::pi);
    const auto rho = pluss::series::full({cells}, 1.16, f64);
    const auto flow = build(grid, rho, pluss::series::full({cells}, speed, f64), pluss::series::full({cells}, 1e5, f64));
    return species::make(flow, binary(x.sin().mul(0.3).add(0.5)), grid);
  };
  // the mean of a quantity over the cells, and its largest departure from that mean
  const auto spread = [&](const pluss::Series &s) { return flat(s.amax().sub(s.amin()))[0]; };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = make_grid(cells, 1.0);
  const auto s = wave(grid);
  const auto again = species::from_density(s.flow(), s.partial_density(), grid);
  out.writeln("largest difference =", flat(again.partial_density().si_value().sub(s.partial_density().si_value()).abs().amax())[0]);
}
```

Output

```text
largest difference = 0.000e+00
```
<!-- /example -->

### Example 3

A species that is absent from part of the grid is allowed: zero partial density in half the cells, and the other species fills them.

<!-- example: natsci/reference/gasspecies/from_density_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace species = pluss::subsp::natsci::physics::fluids::gas::species;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace species = gas::species;
  namespace transport = pluss::subsp::natsci::chemistry::transport;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic grid of n cells over the given length
  const auto make_grid = [](std::int64_t n, double length) {
    return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))});
  };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(0.4).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  // the mass fractions of a two-species mixture from the first one: the species axis comes first, then the cells
  const auto binary = [&](const pluss::Series &first) { return first.unsqueeze(0).unite(std::vector<pluss::Series>{first.neg().add(1.0).unsqueeze(0)}, 0); };
  // nitrogen and oxygen with their Lennard-Jones data, as the transport of a two-species mixture
  const auto air = [&](const pluss::Series &like) {
    std::vector<transport::SpeciesData> data(2);
    data[0] = {"N2", 1, 97.53, 3.621, 0.0, 4.0, 0.0280134};
    data[1] = {"O2", 1, 106.7, 3.458, 0.0, 3.8, 0.0319988};
    return transport::GasTransport(data, like);
  };
  // a density wave carried at 100 m/s by a uniform pressure of 1 bar, with the nitrogen fraction 0.5 + 0.3 sin(2 pi x)
  const std::int64_t cells = 64;
  const double speed = 100.0;
  const auto wave = [&](const auto &grid) {
    const auto x = centres(cells, 1.0).mul(2.0 * std::numbers::pi);
    const auto rho = pluss::series::full({cells}, 1.16, f64);
    const auto flow = build(grid, rho, pluss::series::full({cells}, speed, f64), pluss::series::full({cells}, 1e5, f64));
    return species::make(flow, binary(x.sin().mul(0.3).add(0.5)), grid);
  };
  // the mean of a quantity over the cells, and its largest departure from that mean
  const auto spread = [&](const pluss::Series &s) { return flat(s.amax().sub(s.amin()))[0]; };
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto grid = make_grid(8, 1.0);
  const auto flow = build(grid, pluss::series::full({8}, 1.0, f64), pluss::series::zeros({8}, f64), pluss::series::full({8}, 1e5, f64));
  const auto first = pluss::series::make({1.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0});
  const auto s = species::from_density(flow, SeriesQuantity<gas::Density>::from_si(binary(first)), grid);
  out.writeln("species 0 =", flat(s.partial_density().si_value().select(0, 0)));
  out.writeln("species 1 =", flat(s.partial_density().si_value().select(0, 1)));
}
```

Output

```text
species 0 = [1.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0]
species 1 = [0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0]
```
<!-- /example -->

### Example 4

Partial densities that do not add to the density, or that are negative, are refused.

<!-- example: natsci/reference/gasspecies/from_density_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace species = pluss::subsp::natsci::physics::fluids::gas::species;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace species = gas::species;
  namespace transport = pluss::subsp::natsci::chemistry::transport;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic grid of n cells over the given length
  const auto make_grid = [](std::int64_t n, double length) {
    return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))});
  };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(0.4).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  // the mass fractions of a two-species mixture from the first one: the species axis comes first, then the cells
  const auto binary = [&](const pluss::Series &first) { return first.unsqueeze(0).unite(std::vector<pluss::Series>{first.neg().add(1.0).unsqueeze(0)}, 0); };
  // nitrogen and oxygen with their Lennard-Jones data, as the transport of a two-species mixture
  const auto air = [&](const pluss::Series &like) {
    std::vector<transport::SpeciesData> data(2);
    data[0] = {"N2", 1, 97.53, 3.621, 0.0, 4.0, 0.0280134};
    data[1] = {"O2", 1, 106.7, 3.458, 0.0, 3.8, 0.0319988};
    return transport::GasTransport(data, like);
  };
  // a density wave carried at 100 m/s by a uniform pressure of 1 bar, with the nitrogen fraction 0.5 + 0.3 sin(2 pi x)
  const std::int64_t cells = 64;
  const double speed = 100.0;
  const auto wave = [&](const auto &grid) {
    const auto x = centres(cells, 1.0).mul(2.0 * std::numbers::pi);
    const auto rho = pluss::series::full({cells}, 1.16, f64);
    const auto flow = build(grid, rho, pluss::series::full({cells}, speed, f64), pluss::series::full({cells}, 1e5, f64));
    return species::make(flow, binary(x.sin().mul(0.3).add(0.5)), grid);
  };
  // the mean of a quantity over the cells, and its largest departure from that mean
  const auto spread = [&](const pluss::Series &s) { return flat(s.amax().sub(s.amin()))[0]; };
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto grid = make_grid(4, 1.0);
  const auto flow = build(grid, pluss::series::full({4}, 1.16, f64), pluss::series::zeros({4}, f64), pluss::series::full({4}, 1e5, f64));
  const auto ones = pluss::series::ones({4}, f64);
  try {
    species::from_density(flow, SeriesQuantity<gas::Density>::from_si(binary(ones.mul(0.5))), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    species::from_density(flow, SeriesQuantity<gas::Density>::from_si(binary(ones.mul(1.5))), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::species::from_density: species partial densities must sum to total density in every cell
natsci::fluids::gas::species::from_density: species partial densities must be finite and non-negative
```
<!-- /example -->

## See Also

- [`gas::make`](../gas/make.md) builds the gas state.
- [`gas::species::make`](make.md) builds the state from mass fractions.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make.html">
    <span class="label">Previous</span>
    <span class="title">make</span>
  </a>
  <a class="next-link" href="mass_fractions.html">
    <span class="label">Next</span>
    <span class="title">mass_fractions</span>
  </a>
</div>
<!-- apiref:nav:end -->
