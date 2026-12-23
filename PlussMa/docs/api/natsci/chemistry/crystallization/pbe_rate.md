# `cr::pbe_rate`

[Back to Crystallization](../crystallization.md)

The population balance of a continuous crystallizer on a size grid.

## Signature

```cpp
pluss::Series cr::pbe_rate(
    const pluss::Series& state,
    const pbe::Grid& grid,
    const cr::Msmpr& p);
```

## What It Does

The right-hand side of the full population balance of the crystallizer of [`cr::moment_rate`](moment_rate.md), not only its moments: the density {math}`n` on the bins of `grid` obeys {math}`\partial n/\partial t + G\,\partial n/\partial L = -n/\tau`, new crystals enter at the smallest size with the flux {math}`B`, and the solute balance closes the equations. The convection is discretised by a finite-volume scheme with a van Leer limiter. Integrate it in time with `pbe::ssprk3` or `dynamics::simulate`; the time step must keep {math}`G\,\Delta t` below the bin width.

## Parameters

`state`
: The state `[c, n_1, ..., n_B]`: the concentration followed by the density in each of the `B` bins, as a `Series` whose last axis has `B + 1` entries; leading axes are lanes.

`grid`
: The size grid, from `pbe::uniform_grid(lo, hi, bins)` (or `geometric_grid`); its bins hold the density.

`p`
: The `cr::Msmpr` parameters (the table of [`cr::moment_rate`](moment_rate.md)).

## Returns

The rates of change, a `Series` of the shape of `state`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

Starting on the steady-state distribution and concentration, the rate of the concentration is nearly zero and the rate of the density is below 0.1% of {math}`n/\tau` in the interior bins. The two bins next to the nucleation inflow and the last bin, where the outflow uses the cell value, are first-order and differ by order one: the discretisation error at the ends of the grid.

<!-- example: natsci/reference/crystallization/pbe_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace cr = pluss::subsp::natsci::chemistry::crystallization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace cr = chemistry::crystallization;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  namespace pbe = pluss::subsp::natsci::common::population_balance;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double kb = cr::boltzmann();
  // a continuous crystallizer: residence time 600 s, feed 5 and saturation 2 kg/m^3, growth G = 1e-6 (c - c_sat), birth B = 1e10 (c - c_sat) mu_3
  const auto crystallizer = [] {
    cr::Msmpr p;
    p.residence_time = 600.0;
    p.feed_concentration = 5.0;
    p.saturation = 2.0;
    p.growth_constant = 1e-6;
    p.growth_order = 1.0;
    p.nucleation_constant = 1e10;
    p.nucleation_order = 1.0;
    p.magma_order = 1.0;
    p.crystal_density = 2000.0;
    p.shape_factor = 0.5;
    return p;
  };
  const auto one = pluss::series::zeros({}, f64);
  // the nucleation of a droplet of water vapour: interfacial energy 0.072 J/m^2, molecular volume 3.0e-29 m^3 at 293 K
  const double gamma = 0.072, volume = 3.0e-29, temperature = 293.0;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto p = crystallizer();
  const auto s = cr::steady_state(one, p);
  const double mean = s.growth.item<double>() * 600.0;
  const auto grid = pbe::uniform_grid(0.0, 8.0 * mean, 80);
  const auto centres = pluss::series::make(grid.centers);
  const auto n = cr::exponential_density(centres, s.n0, s.growth, 600.0);
  const auto state = s.concentration.unsqueeze(0).unite(std::vector<pluss::Series>{n}, 0);
  const auto rate = cr::pbe_rate(state, grid, p);
  out.writeln("rate of the concentration =", flat(rate.select(0, 0))[0]);
  const auto rel = rate.slice(0, 1, 81, 1).div(n).mul(600.0);
  out.writeln("rate / (n / tau) in the first three bins =", flat(rel.slice(0, 0, 3, 1)));
  out.writeln("rate / (n / tau) in the last bin =", flat(rel.slice(0, 79, 80, 1))[0]);
  out.writeln("largest |rate / (n / tau)| in the other bins =", flat(rel.slice(0, 3, 79, 1).abs().amax())[0]);
}
```

Output

```text
rate of the concentration = 6.430e-05
rate / (n / tau) in the first three bins = [-8.039e-01, 4.137e-01, -8.325e-04]
rate / (n / tau) in the last bin = -5.004e-01
largest |rate / (n / tau)| in the other bins = 8.325e-04
```
<!-- /example -->

### Example 2

Integration of the full balance from the steady state with the third moment increased by 10% (the density scaled by 1.1): the third moment from the density returns toward its steady value.

<!-- example: natsci/reference/crystallization/pbe_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace cr = pluss::subsp::natsci::chemistry::crystallization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace cr = chemistry::crystallization;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  namespace pbe = pluss::subsp::natsci::common::population_balance;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double kb = cr::boltzmann();
  // a continuous crystallizer: residence time 600 s, feed 5 and saturation 2 kg/m^3, growth G = 1e-6 (c - c_sat), birth B = 1e10 (c - c_sat) mu_3
  const auto crystallizer = [] {
    cr::Msmpr p;
    p.residence_time = 600.0;
    p.feed_concentration = 5.0;
    p.saturation = 2.0;
    p.growth_constant = 1e-6;
    p.growth_order = 1.0;
    p.nucleation_constant = 1e10;
    p.nucleation_order = 1.0;
    p.magma_order = 1.0;
    p.crystal_density = 2000.0;
    p.shape_factor = 0.5;
    return p;
  };
  const auto one = pluss::series::zeros({}, f64);
  // the nucleation of a droplet of water vapour: interfacial energy 0.072 J/m^2, molecular volume 3.0e-29 m^3 at 293 K
  const double gamma = 0.072, volume = 3.0e-29, temperature = 293.0;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = crystallizer();
  const auto s = cr::steady_state(one, p);
  const double mean = s.growth.item<double>() * 600.0;
  const auto grid = pbe::uniform_grid(0.0, 10.0 * mean, 100);
  const auto n = cr::exponential_density(pluss::series::make(grid.centers), s.n0, s.growth, 600.0);
  const auto start = s.concentration.unsqueeze(0).unite(std::vector<pluss::Series>{n.mul(1.1)}, 0);
  const dynamics::RateFn rate = [&](const pluss::Series &y) { return cr::pbe_rate(y, grid, p); };
  const double steady_mu3 = cr::steady_moment(s.n0, s.growth, 600.0, 3).item<double>();
  auto y = start;
  double t = 0.0;
  for (const double stop : {0.0, 3000.0, 6000.0}) {
    if (stop > t) y = pbe::ssprk3(rate, y, t, stop, static_cast<std::int64_t>((stop - t) / 20.0));
    t = stop;
    out.writeln("t / tau =", stop / 600.0, " mu3 / steady mu3 =", flat(pbe::moment(y.slice(0, 1, 101, 1), grid, 3.0))[0] / steady_mu3, " c =", flat(y.select(0, 0))[0]);
  }
}
```

Output

```text
t / tau = 0.0000  mu3 / steady mu3 = 1.0891  c = 2.1065
t / tau = 5.0000  mu3 / steady mu3 = 0.9921  c = 2.1067
t / tau = 10.0000  mu3 / steady mu3 = 0.9913  c = 2.1068
```
<!-- /example -->

### Example 3

The same balance in a batch of two crystallizers with different residence times, as lanes.

<!-- example: natsci/reference/crystallization/pbe_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace cr = pluss::subsp::natsci::chemistry::crystallization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace cr = chemistry::crystallization;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  namespace pbe = pluss::subsp::natsci::common::population_balance;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double kb = cr::boltzmann();
  // a continuous crystallizer: residence time 600 s, feed 5 and saturation 2 kg/m^3, growth G = 1e-6 (c - c_sat), birth B = 1e10 (c - c_sat) mu_3
  const auto crystallizer = [] {
    cr::Msmpr p;
    p.residence_time = 600.0;
    p.feed_concentration = 5.0;
    p.saturation = 2.0;
    p.growth_constant = 1e-6;
    p.growth_order = 1.0;
    p.nucleation_constant = 1e10;
    p.nucleation_order = 1.0;
    p.magma_order = 1.0;
    p.crystal_density = 2000.0;
    p.shape_factor = 0.5;
    return p;
  };
  const auto one = pluss::series::zeros({}, f64);
  // the nucleation of a droplet of water vapour: interfacial energy 0.072 J/m^2, molecular volume 3.0e-29 m^3 at 293 K
  const double gamma = 0.072, volume = 3.0e-29, temperature = 293.0;
  out.print_defaults(PrintOptions{}.sci(4));
  auto p = crystallizer();
  p.residence_time = pluss::series::make({600.0, 900.0});
  const auto grid = pbe::uniform_grid(0.0, 5e-4, 50);
  const auto n = pluss::series::full({2, 50}, 1e12, f64);
  const auto state = pluss::series::full({2, 1}, 4.0, f64).unite(std::vector<pluss::Series>{n}, 1);
  const auto rate = cr::pbe_rate(state, grid, p);
  out.writeln("shape =", rate.sizes(), " rate of the concentration =", flat(rate.select(1, 0)));
}
```

Output

```text
shape = [2, 51]  rate of the concentration = [-2.4833e-01, -2.4889e-01]
```
<!-- /example -->

## See Also

- [`cr::moment_rate`](moment_rate.md) is the moment form.
- [`cr::steady_state`](steady_state.md) is the distribution this converges to.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="exponential_density.html">
    <span class="label">Previous</span>
    <span class="title">exponential_density</span>
  </a>
</div>
<!-- apiref:nav:end -->
