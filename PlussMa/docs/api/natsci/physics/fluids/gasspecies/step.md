# `species::step`

[Back to Compressible flow of a mixture](../gasspecies.md)

One time step of the flow and the species.

## Signature

```cpp
gas::species::StepResult gas::species::step(
    const gas::species::State& state,
    const spatial::PeriodicGrid& grid,
    common::ScalarQuantity<common::Time> width,
    const gas::Model& model = {},
    const gas::species::Options& options = {});
```

## What It Does

Advances the gas and the partial densities by one step of the scheme of `options.flow.rule`. The species travel with the same numerical fluxes as the mass, so a fraction that is uniform stays uniform. If a stage would give a negative density, pressure or partial density, it is replaced by a first-order, Rusanov flux stage in the cells where it fails, so the fractions stay between 0 and 1. The step is refused when it is above the stability limit of [`gas::species::limits`](limits.md), unless `options.flow.enforce` is `false`.

## Parameters

`state`
: The `gas::species::State`: the gas state and the partial density of every species.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`width`
: The step in seconds, positive; not above the allowed limit while `options.flow.enforce` is `true`.

`model`
: The `gas::Model` of the gas: the ratio of specific heats `gamma`, the floors `rho_floor` and `p_floor` and the specific gas constant `gas_constant`; the full table is on [`gas::step`](../gas/step.md).

`options`
: The `gas::species::Options` of [`gas::species::rate`](rate.md); `options.flow.rule` is the scheme (`Euler`, `Rk2` or `Rk3`).

## Returns

A `gas::species::StepResult` with `state`, the new `gas::species::State`, `limit`, the stability limit of the step in every cell, and `flux_evaluations`, the number of flux evaluations: 1 for `Euler`, 2 for `Rk2` and 3 for `Rk3` unless a stage was limited.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::species`) when the width is not positive and finite, it exceeds the stability limit while `enforce` is set, the options are invalid, or the new state is not valid.

## Practical Examples

### Example 1

One step of a density wave at 100 m/s: the total mass of each species is unchanged to rounding, and the composition moves with the flow (the exact solution is the initial profile shifted by {math}`ut`).

<!-- example: natsci/reference/gasspecies/step_1.cpp -->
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
  const auto width = seconds(0.9 * flat(species::limits(s, grid).allowed.si_value().amin())[0]);
  const auto r = species::step(s, grid, width);
  const auto before = s.partial_density().si_value().sum(1, false);
  const auto after = r.state.partial_density().si_value().sum(1, false);
  const auto exact = centres(cells, 1.0).sub(speed * width.si_value()).mul(2.0 * std::numbers::pi).sin().mul(0.3).add(0.5);
  out.writeln("step =", width.si_value(), " flux evaluations =", r.flux_evaluations);
  out.writeln("species mass change =", flat(after.sub(before)), " scale =", flat(before));
  out.writeln("largest difference of the nitrogen fraction from the exact =", flat(species::mass_fractions(r.state, grid).select(0, 0).sub(exact).abs().amax())[0]);
}
```

Output

```text
step = 1.414e-05  flux evaluations = 2
species mass change = [0.000e+00, 7.105e-15]  scale = [3.712e+01, 3.712e+01]
largest difference of the nitrogen fraction from the exact = 1.219e-04
```
<!-- /example -->

### Example 2

The three schemes: one, two and three flux evaluations for each step. A single step is dominated by the error of the spatial reconstruction, so the three agree to three digits; the higher schemes pay off over many steps.

<!-- example: natsci/reference/gasspecies/step_2.cpp -->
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
  const auto width = seconds(0.9 * flat(species::limits(s, grid).allowed.si_value().amin())[0]);
  const auto exact = centres(cells, 1.0).sub(speed * width.si_value()).mul(2.0 * std::numbers::pi).sin().mul(0.3).add(0.5);
  for (const auto rule : {gas::Rule::Euler, gas::Rule::Rk2, gas::Rule::Rk3}) {
    species::Options options;
    options.flow.rule = rule;
    const auto r = species::step(s, grid, width, {}, options);
    out.writeln("rule", static_cast<int>(rule), " flux evaluations =", r.flux_evaluations, " error =", flat(species::mass_fractions(r.state, grid).select(0, 0).sub(exact).abs().amax())[0]);
  }
}
```

Output

```text
rule 0  flux evaluations = 1  error = 1.190e-04
rule 1  flux evaluations = 2  error = 1.219e-04
rule 2  flux evaluations = 3  error = 1.220e-04
```
<!-- /example -->

### Example 3

With diffusion a sine in the composition has less amplitude after the step, and the total masses are unchanged. The step is far shorter than the diffusion time, so the change is small, about 1e-8 of the amplitude: the loss is compared with {math}`Dk^2\,\Delta t` for {math}`D` = 2.1e-5 m²/s.

<!-- example: natsci/reference/gasspecies/step_3.cpp -->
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
  const auto flow = build(grid, pluss::series::full({cells}, 1.16, f64), pluss::series::zeros({cells}, f64), pluss::series::full({cells}, 1e5, f64));
  const auto s = species::make(flow, binary(centres(cells, 1.0).mul(2.0 * std::numbers::pi).sin().mul(0.3).add(0.5)), grid);
  const auto tr = air(flow.density().si_value());
  species::Options options;
  options.transport = &tr;
  const auto width = seconds(0.9 * flat(species::limits(s, grid, {}, options).allowed.si_value().amin())[0]);
  const auto r = species::step(s, grid, width, {}, options);
  const auto a = species::mass_fractions(s, grid).select(0, 0), b = species::mass_fractions(r.state, grid).select(0, 0);
  const double k = 2.0 * std::numbers::pi;
  out.writeln("relative loss of the amplitude =", (spread(a) - spread(b)) / spread(a), " D k^2 t with D = 2.1e-5 m^2/s =", 2.1e-5 * k * k * width.si_value());
  out.writeln("nitrogen mass change =", flat(r.state.partial_density().si_value().select(0, 0).sum().sub(s.partial_density().si_value().select(0, 0).sum()))[0]);
}
```

Output

```text
relative loss of the amplitude = 1.523e-08  D k^2 t with D = 2.1e-5 m^2/s = 1.510e-08
nitrogen mass change = 1.421e-14
```
<!-- /example -->

### Example 4

A step above the limit is refused.

<!-- example: natsci/reference/gasspecies/step_4.cpp -->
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
  const auto grid = make_grid(cells, 1.0);
  const auto s = wave(grid);
  try {
    species::step(s, grid, seconds(1.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::species::step: width exceeds the acoustic or diffusion stability limit
```
<!-- /example -->

## See Also

- [`gas::species::evolve`](evolve.md) and [`gas::species::evolve_to`](evolve_to.md) repeat it.
- [`gas::species::rate`](rate.md) is the right-hand side.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="limits.html">
    <span class="label">Previous</span>
    <span class="title">limits</span>
  </a>
  <a class="next-link" href="evolve.html">
    <span class="label">Next</span>
    <span class="title">evolve</span>
  </a>
</div>
<!-- apiref:nav:end -->
