# `species::make`

[Back to Compressible flow of a mixture](../gasspecies.md)

A mixture state from the gas state and the mass fractions.

## Signature

```cpp
gas::species::State gas::species::make(
    const gas::State& flow,
    const Series& mass_fractions,
    const spatial::PeriodicGrid& grid);
```

## What It Does

Joins a gas state to the composition of the gas. The composition is given as mass fractions, one lane for every species, and the state stores the partial densities {math}`\rho Y_k`, which are what the flow carries. The species axis comes just before the spatial axes: for a one-dimensional grid of n cells and k species the fractions have the shape {math}`[k, n]`, and with a batch of states in front it is {math}`[b, k, n]`. Use it when the composition is known as fractions; use [`gas::species::from_density`](from_density.md) when the partial densities are known. The result has `flow()`, the gas state, and `partial_density()`, the partial densities in kg/m³; the partial densities add up to the density of the gas in every cell.

## Parameters

`flow`
: The `gas::State` of the gas.

`mass_fractions`
: The mass fraction of every species in every cell, non-negative and adding to 1 in every cell (to 2e-12, or 2e-5 in single precision). It must match the gas state in shape, type and platform, with the species axis added before the spatial axes.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

## Returns

A `gas::species::State`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::species`) when the fractions do not have a species axis before the spatial axes, a species lane does not match the gas density in shape, type or platform, a fraction is negative or not finite, or the fractions of a cell do not add to one.

## Practical Examples

### Example 1

A uniform mixture of 30% nitrogen and 70% oxygen at a density of 1.16 kg/m³: the partial densities are 0.348 and 0.812 in every cell, and add to the density.

<!-- example: natsci/reference/gasspecies/make_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto grid = make_grid(8, 1.0);
  const auto flow = build(grid, pluss::series::full({8}, 1.16, f64), pluss::series::zeros({8}, f64), pluss::series::full({8}, 1e5, f64));
  const auto s = species::make(flow, binary(pluss::series::full({8}, 0.3, f64)), grid);
  const auto rho = s.partial_density().si_value();
  out.writeln("partial density shape =", rho.sizes(), " first cell =", flat(rho.select(1, 0)), " sum =", flat(rho.sum(0, false).select(0, 0))[0]);
}
```

Output

```text
partial density shape = [2, 8]  first cell = [0.348, 0.812]  sum = 1.160
```
<!-- /example -->

### Example 2

A composition that varies along the grid: the partial densities follow the sine, and the fractions read back from the state are the ones that were given.

<!-- example: natsci/reference/gasspecies/make_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto grid = make_grid(cells, 1.0);
  const auto s = wave(grid);
  const auto given = binary(centres(cells, 1.0).mul(2.0 * std::numbers::pi).sin().mul(0.3).add(0.5));
  out.writeln("nitrogen partial density, cells 0 and 16 =", flat(s.partial_density().si_value().select(0, 0).slice(0, 0, 17, 16)));
  out.writeln("largest difference of the fractions read back =", flat(species::mass_fractions(s, grid).sub(given).abs().amax())[0]);
}
```

Output

```text
nitrogen partial density, cells 0 and 16 = [0.5971, 0.9276]
largest difference of the fractions read back = 0.0000
```
<!-- /example -->

### Example 3

A batch of two states: the fractions get a leading batch axis, as the gas state does, and so does the partial density.

<!-- example: natsci/reference/gasspecies/make_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto grid = make_grid(8, 1.0);
  const auto rho = pluss::series::full({2, 8}, 1.16, f64);
  const auto zero = pluss::series::zeros({2, 8}, f64);
  const auto flow = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(zero.unsqueeze(1)),
                              SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({2, 8}, 2.5e5, f64)), grid);
  const auto first = pluss::series::make({{0.2, 0.2, 0.2, 0.2, 0.2, 0.2, 0.2, 0.2}, {0.9, 0.9, 0.9, 0.9, 0.9, 0.9, 0.9, 0.9}});
  const auto fractions = first.unsqueeze(1).unite(std::vector<pluss::Series>{first.neg().add(1.0).unsqueeze(1)}, 1);
  const auto s = species::make(flow, fractions, grid);
  out.writeln("fractions shape =", fractions.sizes(), " partial density shape =", s.partial_density().si_value().sizes());
  out.writeln("species 0 of the two states =", flat(s.partial_density().si_value().select(1, 0).select(1, 0)));
}
```

Output

```text
fractions shape = [2, 2, 8]  partial density shape = [2, 2, 8]
species 0 of the two states = [0.232, 1.044]
```
<!-- /example -->

### Example 4

Fractions that do not add to one, that are negative, or that lack the species axis are refused.

<!-- example: natsci/reference/gasspecies/make_4.cpp -->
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
    species::make(flow, binary(ones.mul(0.3)).mul(0.9), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    species::make(flow, binary(ones.mul(1.2)), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    species::make(flow, ones.mul(0.3), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::species::make: mass fractions must sum to one in every cell
natsci::fluids::gas::species::make: mass fractions must be finite and non-negative
natsci::fluids::gas::species::make: species density must add one species axis before the spatial axes
```
<!-- /example -->

## See Also

- [`gas::make`](../gas/make.md) builds the gas state.
- [`gas::species::from_density`](from_density.md) builds the state from the partial densities.
- [`gas::species::mass_fractions`](mass_fractions.md) reads the fractions back.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="from_density.html">
    <span class="label">Next</span>
    <span class="title">from_density</span>
  </a>
</div>
<!-- apiref:nav:end -->
