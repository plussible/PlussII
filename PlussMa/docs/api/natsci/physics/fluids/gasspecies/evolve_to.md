# `species::evolve_to`

[Back to Compressible flow of a mixture](../gasspecies.md)

The flow and the species up to a time, with the step chosen by the stability limit.

## Signature

```cpp
gas::species::FlowPath gas::species::evolve_to(
    const gas::species::State& initial,
    const spatial::PeriodicGrid& grid,
    common::ScalarQuantity<common::Time> start,
    common::ScalarQuantity<common::Time> stop,
    const gas::Model& model = {},
    const gas::species::RunOptions& options = {});
```

## What It Does

Advances from `start` to `stop`, choosing every step as `options.safety` times the allowed limit of [`gas::species::limits`](limits.md) at that moment, never above `options.max_step`, and shortening the last step to end at `stop`. Use it to reach a time without choosing the step; use [`gas::species::evolve`](evolve.md) for a fixed step.

## Parameters

`initial`
: The `gas::species::State` at `start`.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`start`, `stop`
: The initial and final times; `stop` must be later.

`model`
: The `gas::Model` of the gas: the ratio of specific heats `gamma`, the floors `rho_floor` and `p_floor` and the specific gas constant `gas_constant`; the full table is on [`gas::step`](../gas/step.md).

`options`
: `gas::species::RunOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `safety` | `double` | `0.9` | The fraction of the allowed step that is taken, in (0, 1]. |
| `min_step` | `ScalarQuantity<Time>` | 0 | The smallest step; a stable step below it is an error. |
| `max_step` | `ScalarQuantity<Time>` | infinity | The largest step. |
| `max_steps` | `std::int64_t` | `100000` | The most steps taken. |
| `step` | `gas::species::Options` | defaults | The scheme, reconstruction, flux and transport of each step, see [`gas::species::rate`](rate.md). |

## Returns

A `gas::species::FlowPath` whose last time is `stop`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::species`) when the options are invalid, the stability limit gives no positive step, the stable step falls below `min_step`, or `max_steps` steps do not reach `stop` (the last two with the message `natsci::solve::march_to: max_steps reached before stop`); a `stop` that is not later than `start` is refused by `natsci::solve::march_to`.

## Practical Examples

### Example 1

Half a period of the wave: at 100 m/s the profile is shifted by half a wavelength, so the nitrogen fraction is the initial one with its sign reversed about 0.5.

<!-- example: natsci/reference/gasspecies/evolve_to_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto grid = make_grid(cells, 1.0);
  const auto s = wave(grid);
  const auto path = species::evolve_to(s, grid, seconds(0.0), seconds(0.005));
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto pd = path.trajectory.state().get<gas::Density>("species_density").si_value();
  const std::int64_t last = pd.size(0) - 1;
  const auto y = pd.select(0, last).select(0, 0).div(de.select(0, last));
  const auto exact = centres(cells, 1.0).sub(0.5).mul(2.0 * std::numbers::pi).sin().mul(0.3).add(0.5);
  out.writeln("steps =", path.steps, " last time =", flat(path.trajectory.coordinate().si_value().select(0, last))[0]);
  out.writeln("largest difference of the nitrogen fraction from the exact =", flat(y.sub(exact).abs().amax())[0]);
}
```

Output

```text
steps = 354  last time = 5.00000e-03
largest difference of the nitrogen fraction from the exact = 1.07226e-02
```
<!-- /example -->

### Example 2

Taking a smaller fraction of the allowed step, and capping the step: more steps reach the same time, and the result barely moves, because the error is that of the space discretisation (the limited slopes flatten the extremes of the sine), not of the time stepping.

<!-- example: natsci/reference/gasspecies/evolve_to_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto grid = make_grid(cells, 1.0);
  const auto s = wave(grid);
  const auto exact = centres(cells, 1.0).sub(0.5).mul(2.0 * std::numbers::pi).sin().mul(0.3).add(0.5);
  for (const double safety : {0.9, 0.45}) {
    species::RunOptions options;
    options.safety = safety;
    const auto path = species::evolve_to(s, grid, seconds(0.0), seconds(0.005), {}, options);
    const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
    const auto pd = path.trajectory.state().get<gas::Density>("species_density").si_value();
    const std::int64_t last = pd.size(0) - 1;
    out.writeln("safety =", safety, " steps =", path.steps, " error =", flat(pd.select(0, last).select(0, 0).div(de.select(0, last)).sub(exact).abs().amax())[0]);
  }
  species::RunOptions capped;
  capped.max_step = seconds(1e-5);
  out.writeln("with max_step 1e-5: steps =", species::evolve_to(s, grid, seconds(0.0), seconds(0.005), {}, capped).steps);
}
```

Output

```text
safety = 9.00000e-01  steps = 354  error = 1.07226e-02
safety = 4.50000e-01  steps = 708  error = 1.07209e-02
with max_step 1e-5: steps = 501
```
<!-- /example -->

### Example 3

With diffusion and the third-order scheme: the species masses are conserved, and the run takes the same number of steps as without diffusion because the diffusion limit is far above the acoustic one.

<!-- example: natsci/reference/gasspecies/evolve_to_3.cpp -->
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
  const auto tr = air(s.flow().density().si_value());
  species::RunOptions options;
  options.step.transport = &tr;
  options.step.flow.rule = gas::Rule::Rk3;
  const auto path = species::evolve_to(s, grid, seconds(0.0), seconds(0.002), {}, options);
  const auto pd = path.trajectory.state().get<gas::Density>("species_density").si_value();
  const std::int64_t last = pd.size(0) - 1;
  out.writeln("steps =", path.steps, " flux evaluations =", path.flux_evaluations);
  out.writeln("species mass change =", flat(pd.select(0, last).sum(1, false).sub(pd.select(0, 0).sum(1, false))));
}
```

Output

```text
steps = 142  flux evaluations = 426
species mass change = [-3.1264e-13, -3.1974e-13]
```
<!-- /example -->

### Example 4

A limit of three steps does not reach the stop time, and a stop time before the start is refused (the messages are those of the marching routine).

<!-- example: natsci/reference/gasspecies/evolve_to_4.cpp -->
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
  species::RunOptions few;
  few.max_steps = 3;
  try {
    species::evolve_to(s, grid, seconds(0.0), seconds(0.005), {}, few);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    species::evolve_to(s, grid, seconds(1.0), seconds(0.5));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::solve::march_to: max_steps reached before stop
natsci::solve::march_to: stop must be finite and greater than start
```
<!-- /example -->

## See Also

- [`gas::species::evolve`](evolve.md) takes a fixed step.
- [`gas::species::step`](step.md) is one step.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="evolve.html">
    <span class="label">Previous</span>
    <span class="title">evolve</span>
  </a>
</div>
<!-- apiref:nav:end -->
