# `species::evolve`

[Back to Compressible flow of a mixture](../gasspecies.md)

A fixed number of steps of the flow and the species.

## Signature

```cpp
gas::species::FlowPath gas::species::evolve(
    const gas::species::State& initial,
    const spatial::PeriodicGrid& grid,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> width,
    std::int64_t steps,
    const gas::Model& model = {},
    const gas::species::Options& options = {});
```

## What It Does

Takes `steps` steps of the same `width` from `start`, with [`gas::species::step`](step.md), and keeps every state. Use it when the step is chosen in advance, for a fixed number of steps; use [`gas::species::evolve_to`](evolve_to.md) to reach a time with the step chosen by the stability limit. The path holds the density, the momentum density, the energy density and the partial densities (`species_density`) at the `steps + 1` times from `start`.

## Parameters

`initial`
: The `gas::species::State` at `start`.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`start`
: The time of the initial state.

`width`
: The step; positive and not above the stability limit of any of the states along the path.

`steps`
: The number of steps, zero or more; zero returns the initial state alone.

`model`
: The `gas::Model` of the gas: the ratio of specific heats `gamma`, the floors `rho_floor` and `p_floor` and the specific gas constant `gas_constant`; the full table is on [`gas::step`](../gas/step.md).

`options`
: The `gas::species::Options` of [`gas::species::rate`](rate.md).

## Returns

A `gas::species::FlowPath` with `trajectory`, the times and the states `density`, `momentum`, `energy` and `species_density` along its first axis, `steps`, the number of steps taken, and `flux_evaluations`, the total number of flux evaluations.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::species`) when the number of steps is negative (message `natsci::solve::march: steps must be non-negative`) (zero steps return the initial state alone), a step is refused, or the options are invalid.

## Practical Examples

### Example 1

The wave carried for 100 steps: the species masses do not change, and the nitrogen profile has moved by {math}`u t`, with some damping of the first-order scheme.

<!-- example: natsci/reference/gasspecies/evolve_1.cpp -->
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
  const auto path = species::evolve(s, grid, seconds(0.0), width, 100);
  const auto pd = path.trajectory.state().get<gas::Density>("species_density").si_value();
  const auto t = 100.0 * width.si_value();
  const auto exact = centres(cells, 1.0).sub(speed * t).mul(2.0 * std::numbers::pi).sin().mul(0.3).add(0.5);
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  out.writeln("steps =", path.steps, " flux evaluations =", path.flux_evaluations, " time =", t, " times stored =", pd.size(0));
  out.writeln("species mass change =", flat(pd.select(0, 100).sum(1, false).sub(pd.select(0, 0).sum(1, false))));
  out.writeln("largest difference of the nitrogen fraction from the exact =", flat(pd.select(0, 100).select(0, 0).div(de.select(0, 100)).sub(exact).abs().amax())[0]);
}
```

Output

```text
steps = 100  flux evaluations = 200  time = 1.414e-03  times stored = 101
species mass change = [0.000e+00, -7.105e-15]
largest difference of the nitrogen fraction from the exact = 4.382e-03
```
<!-- /example -->

### Example 2

A sine in the composition with diffusion and no flow: the amplitude decays as {math}`e^{-Dk^2t}`. The run of 400 steps is short, 4 microseconds on a grid of 1 mm, and the amplitude falls by a third of a per cent; the ratio of the amplitudes is compared with the closed form for {math}`D` = 2.1e-5 m²/s, the coefficient that the mixture-averaged formula gives for nitrogen and oxygen at these conditions (see [`gas::species::rate`](rate.md)).

<!-- example: natsci/reference/gasspecies/evolve_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const auto grid = make_grid(cells, 1e-3);
  const auto flow = build(grid, pluss::series::full({cells}, 1.16, f64), pluss::series::zeros({cells}, f64), pluss::series::full({cells}, 1e5, f64));
  const auto s = species::make(flow, binary(centres(cells, 1e-3).mul(2.0 * std::numbers::pi / 1e-3).sin().mul(0.3).add(0.5)), grid);
  const auto tr = air(flow.density().si_value());
  species::Options options;
  options.transport = &tr;
  const auto width = seconds(0.5 * flat(species::limits(s, grid, {}, options).allowed.si_value().amin())[0]);
  const std::int64_t steps = 400;
  const auto path = species::evolve(s, grid, seconds(0.0), width, steps, {}, options);
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto pd = path.trajectory.state().get<gas::Density>("species_density").si_value();
  const auto y = pd.select(0, steps).select(0, 0).div(de.select(0, steps));
  const auto y0 = pd.select(0, 0).select(0, 0).div(de.select(0, 0));
  const double t = steps * width.si_value();
  const double k = 2.0 * std::numbers::pi / 1e-3;
  out.writeln("time =", t, " amplitude ratio =", spread(y) / spread(y0), " exp(-D k^2 t) with D = 2.1e-5 m^2/s =", std::exp(-2.1e-5 * k * k * t));
}
```

Output

```text
time = 4.047879e-06  amplitude ratio = 9.966204e-01  exp(-D k^2 t) with D = 2.1e-5 m^2/s = 9.966497e-01
```
<!-- /example -->

### Example 3

The densities stored along the path: the total energy of the gas is conserved over a periodic run, to rounding.

<!-- example: natsci/reference/gasspecies/evolve_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto grid = make_grid(cells, 1.0);
  const auto s = wave(grid);
  const auto width = seconds(0.9 * flat(species::limits(s, grid).allowed.si_value().amin())[0]);
  const auto path = species::evolve(s, grid, seconds(0.0), width, 50);
  const auto en = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value();
  out.writeln("energy at the start =", flat(en.select(0, 0).sum())[0], " change over the run =", flat(en.select(0, 50).sum().sub(en.select(0, 0).sum()))[0]);
}
```

Output

```text
energy at the start = 1.6371e+07  change over the run = 0.0000e+00
```
<!-- /example -->

### Example 4

A negative number of steps, and a step above the limit, are refused.

<!-- example: natsci/reference/gasspecies/evolve_4.cpp -->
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
    species::evolve(s, grid, seconds(0.0), seconds(1e-5), -1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    species::evolve(s, grid, seconds(0.0), seconds(1.0), 3);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::solve::march: steps must be non-negative
natsci::fluids::gas::species::step: width exceeds the acoustic or diffusion stability limit
```
<!-- /example -->

## See Also

- [`gas::species::evolve_to`](evolve_to.md) chooses the step.
- [`gas::species::step`](step.md) is one step.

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
