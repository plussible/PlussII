# `species::limits`

[Back to Compressible flow of a mixture](../gasspecies.md)

The largest stable step of the flow and of the diffusion.

## Signature

```cpp
gas::species::Limits gas::species::limits(
    const gas::species::State& state,
    const spatial::PeriodicGrid& grid,
    const gas::Model& model = {},
    const gas::species::Options& options = {});
```

## What It Does

The stability limits for a step, cell by cell: `flow`, from the acoustic waves and the viscous transport of the gas (as [`gas::limits`](../gas/limits.md)); `diffusion`, from the largest diffusion coefficient of the species, {math}`f\,/\,(D_{max}\sum_a h_a^{-2})` with the fraction {math}`f` of `options.diffusion`; and `allowed`, the smaller of the two. Without `options.transport` the species do not diffuse, so `diffusion` is infinite and `allowed` is the flow limit. Take the smallest of `allowed` for a fixed step, as [`gas::species::step`](step.md) does when it checks the width.

## Parameters

`state`
: The `gas::species::State`: the gas state and the partial density of every species.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`model`
: The `gas::Model` of the gas: the ratio of specific heats `gamma`, the floors `rho_floor` and `p_floor` and the specific gas constant `gas_constant`; the full table is on [`gas::step`](../gas/step.md).

`options`
: The `gas::species::Options` of [`gas::species::rate`](rate.md); the Courant fraction in `options.flow` and the `diffusion` fraction scale the two limits.

## Returns

A `gas::species::Limits` with `flow`, `diffusion` and `allowed`: `common::SeriesQuantity<common::Time>`, one value for every cell of the grid.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::species`) when the options are invalid or the state is not valid.

## Practical Examples

### Example 1

Without transport the species do not diffuse: the diffusion limit is infinite and the allowed step is the acoustic one.

<!-- example: natsci/reference/gasspecies/limits_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(8));
  const auto grid = make_grid(cells, 1.0);
  const auto s = wave(grid);
  const auto l = species::limits(s, grid);
  out.writeln("flow limit =", flat(l.flow.si_value().amin())[0], " diffusion limit =", flat(l.diffusion.si_value().amin())[0], " allowed =", flat(l.allowed.si_value().amin())[0]);
}
```

Output

```text
flow limit = 1.57156560e-05  diffusion limit = inf  allowed = 1.57156560e-05
```
<!-- /example -->

### Example 2

With transport the diffusion limit is {math}`f h^2/D` with {math}`f = 1/2`: for 64 cells and the largest coefficient of 2.4e-5 m²/s it is about 5 s, far above the acoustic limit, so the allowed step is still the acoustic one.

<!-- example: natsci/reference/gasspecies/limits_2.cpp -->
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
  const auto tr = air(s.flow().density().si_value());
  species::Options options;
  options.transport = &tr;
  const auto l = species::limits(s, grid, {}, options);
  const double h = 1.0 / static_cast<double>(cells);
  out.writeln("flow limit =", flat(l.flow.si_value().amin())[0], " diffusion limit =", flat(l.diffusion.si_value().amin())[0], " allowed =", flat(l.allowed.si_value().amin())[0]);
  out.writeln("largest diffusion coefficient implied by the limit, f h^2 / limit =", 0.5 * h * h / flat(l.diffusion.si_value().amin())[0], "m^2/s");
}
```

Output

```text
flow limit = 1.57157e-05  diffusion limit = 5.16956e+00  allowed = 1.57157e-05
largest diffusion coefficient implied by the limit, f h^2 / limit = 2.36133e-05 m^2/s
```
<!-- /example -->

### Example 3

Cells of 2e-8 m, far below the mean free path of a gas and so outside the continuum model, used only to show the crossing: the acoustic limit falls as {math}`h`, the diffusion limit as {math}`h^2`, and below a cell size of about {math}`D/c` the diffusion limit is the smaller one.

<!-- example: natsci/reference/gasspecies/limits_3.cpp -->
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
  const std::int64_t n = 16;
  const auto grid = spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(2e-8)});
  const auto flow = build(grid, pluss::series::full({n}, 1.16, f64), pluss::series::zeros({n}, f64), pluss::series::full({n}, 1e5, f64));
  const auto s = species::make(flow, binary(pluss::series::full({n}, 0.4, f64)), grid);
  const auto tr = air(flow.density().si_value());
  species::Options options;
  options.transport = &tr;
  const auto l = species::limits(s, grid, {}, options);
  out.writeln("flow limit =", flat(l.flow.si_value().amin())[0], " diffusion limit =", flat(l.diffusion.si_value().amin())[0], " allowed =", flat(l.allowed.si_value().amin())[0]);
}
```

Output

```text
flow limit = 2.59064e-11  diffusion limit = 8.92544e-12  allowed = 8.92544e-12
```
<!-- /example -->

### Example 4

A diffusion fraction of zero is refused.

<!-- example: natsci/reference/gasspecies/limits_4.cpp -->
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
  options.diffusion = 0.0;
  try {
    species::limits(s, grid, {}, options);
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

- [`gas::species::step`](step.md) and [`gas::species::evolve_to`](evolve_to.md) use it.
- [`gas::limits`](../gas/limits.md) is the same without species.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rate.html">
    <span class="label">Previous</span>
    <span class="title">rate</span>
  </a>
  <a class="next-link" href="step.html">
    <span class="label">Next</span>
    <span class="title">step</span>
  </a>
</div>
<!-- apiref:nav:end -->
