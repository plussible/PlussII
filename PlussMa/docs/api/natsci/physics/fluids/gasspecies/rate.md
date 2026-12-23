# `species::rate`

[Back to Compressible flow of a mixture](../gasspecies.md)

The rate of change of the gas state and of the partial densities.

## Signature

```cpp
gas::species::Rate gas::species::rate(
    const gas::species::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model = {},
    const gas::species::Options& options = {});
```

## What It Does

The right-hand side of the equations of the flow and of the species: {math}`\partial_t\rho_k = -\nabla\cdot(\rho_k\mathbf u) - \nabla\cdot\mathbf j_k`, where the first term is carried by the same numerical flux as the gas and the second, present when `options.transport` is set, is [`gas::species::diffusive_flux`](diffusive_flux.md). The rates of the species add up to the rate of the density, so the mixture and the gas stay consistent. Call it to check a scheme or to build your own time stepper; [`gas::species::step`](step.md) calls it.

## Parameters

`state`
: The `gas::species::State`: the gas state and the partial density of every species.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`model`
: The `gas::Model` of the gas: the ratio of specific heats `gamma`, the floors `rho_floor` and `p_floor` and the specific gas constant `gas_constant`; the full table is on [`gas::step`](../gas/step.md).

`options`
: `gas::species::Options` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `flow` | `gas::Options` | defaults | The scheme, reconstruction, flux, Courant fraction and viscous transport of the gas, as on [`gas::step`](../gas/step.md). `flow.recon` sets also how the species are carried: `Minmod`, `Mc` and `VanLeer` keep the fractions between their neighbours, `Cell` is first order and the most diffusive. |
| `transport` | `const transport::GasTransport*` | `nullptr` | The mixture's transport data. With `nullptr` the species are only carried by the flow; with an object they also diffuse, with the mixture-averaged diffusion coefficients. It must outlive the call. |
| `diffusion` | `double` | `0.5` | The fraction of the diffusion stability limit that a step may use; in (0, 0.5]. Lower it to keep further from the limit. |

## Returns

A `gas::species::Rate` with `flow`, a `gas::Rate` with the rate of the density, momentum density and energy density, and `partial_density`, the rate of the partial densities in kg/(m³ s).

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::species`) when the options are invalid (the diffusion fraction outside (0, 0.5]), the state is not valid, or the transport does not match the species.

## Practical Examples

### Example 1

A density wave carried by a uniform pressure, without diffusion: the rates of the species add up to the rate of the density in every cell, and over the periodic grid they add up to nothing.

<!-- example: natsci/reference/gasspecies/rate_1.cpp -->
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
  const auto r = species::rate(s, grid);
  const auto total = r.partial_density.si_value().sum(0, false);
  out.writeln("largest |sum of species rates - density rate| =", flat(total.sub(r.flow.density.si_value()).abs().amax())[0]);
  out.writeln("sum over the grid, species 0 =", flat(r.partial_density.si_value().select(0, 0).sum())[0], " scale =", flat(r.partial_density.si_value().select(0, 0).abs().amax())[0]);
}
```

Output

```text
largest |sum of species rates - density rate| = 1.364e-12
sum over the grid, species 0 = 0.000e+00  scale = 2.191e+02
```
<!-- /example -->

### Example 2

With diffusion the conservation is unchanged, and the difference of the two rates is the diffusion rate: for a sine of amplitude {math}`A` in the composition its largest value is {math}`\rho D k^2 A` with {math}`k = 2\pi`, which gives {math}`D` = 2.1e-5 m²/s, the diffusion coefficient of nitrogen in oxygen at 1 bar and 300 K.

<!-- example: natsci/reference/gasspecies/rate_2.cpp -->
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
  const auto tr = air(s.flow().density().si_value());
  species::Options options;
  options.transport = &tr;
  const auto with = species::rate(s, grid, {}, options).partial_density.si_value().select(0, 0);
  const auto without = species::rate(s, grid).partial_density.si_value().select(0, 0);
  const auto extra = with.sub(without);
  out.writeln("sum of the diffusion rate over the grid =", flat(extra.sum())[0], " largest =", flat(extra.abs().amax())[0]);
  const auto y = species::mass_fractions(s, grid).select(0, 0).sub(0.5);
  out.writeln("largest diffusion rate / (rho (2 pi)^2 (Y - 0.5)) =", flat(extra.abs().amax().div(y.abs().amax()).div(1.16 * 4.0 * std::numbers::pi * std::numbers::pi))[0], "m^2/s");
}
```

Output

```text
sum of the diffusion rate over the grid = -1.103e-13  largest = 2.907e-04
largest diffusion rate / (rho (2 pi)^2 (Y - 0.5)) = 2.118e-05 m^2/s
```
<!-- /example -->

### Example 3

A uniform mixture in uniform motion has no rate at all.

<!-- example: natsci/reference/gasspecies/rate_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(2));
  const auto grid = make_grid(16, 1.0);
  const auto flow = build(grid, pluss::series::full({16}, 1.16, f64), pluss::series::full({16}, 50.0, f64), pluss::series::full({16}, 1e5, f64));
  const auto s = species::make(flow, binary(pluss::series::full({16}, 0.4, f64)), grid);
  const auto tr = air(flow.density().si_value());
  species::Options options;
  options.transport = &tr;
  const auto r = species::rate(s, grid, {}, options);
  out.writeln("largest rates: density =", flat(r.flow.density.si_value().abs().amax())[0], " energy =", flat(r.flow.energy.si_value().abs().amax())[0], " species =", flat(r.partial_density.si_value().abs().amax())[0]);
}
```

Output

```text
largest rates: density = 0.00e+00  energy = 0.00e+00  species = 0.00e+00
```
<!-- /example -->

### Example 4

A diffusion fraction outside (0, 0.5] is refused.

<!-- example: natsci/reference/gasspecies/rate_4.cpp -->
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
  const auto grid = make_grid(8, 1.0);
  const auto flow = build(grid, pluss::series::full({8}, 1.16, f64), pluss::series::zeros({8}, f64), pluss::series::full({8}, 1e5, f64));
  const auto s = species::make(flow, binary(pluss::series::full({8}, 0.4, f64)), grid);
  species::Options options;
  options.diffusion = 0.8;
  try {
    species::rate(s, grid, {}, options);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::species: diffusion must be finite and in (0, 0.5]
```
<!-- /example -->

## See Also

- [`gas::species::step`](step.md) advances the state with it.
- [`gas::rate`](../gas/rate.md) is the same for a gas without species.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="diffusive_flux.html">
    <span class="label">Previous</span>
    <span class="title">diffusive_flux</span>
  </a>
  <a class="next-link" href="limits.html">
    <span class="label">Next</span>
    <span class="title">limits</span>
  </a>
</div>
<!-- apiref:nav:end -->
