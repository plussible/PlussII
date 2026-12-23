# `cr::nucleation_barrier`

[Back to Crystallization](../crystallization.md)

The free-energy barrier of forming the critical nucleus.

## Signature

```cpp
pluss::Series cr::nucleation_barrier(
    const pluss::Series& supersaturation,
    const dynamics::Coeff& gamma,
    const dynamics::Coeff& molecular_volume,
    const dynamics::Coeff& temperature);
```

## What It Does

The free energy {math}`\Delta G^* = 16\pi\gamma^3v^2/(3(k_BT\ln S)^2)`, in J, that must be found by fluctuation to form a nucleus of the critical size. It equals {math}`\tfrac43\pi\gamma r^{*2}`, a third of the surface energy of the critical nucleus. A barrier of many {math}`k_BT` makes nucleation rare; it falls with the square of the supersaturation parameter {math}`\ln S`.

## Parameters

`supersaturation`
: The ratio {math}`S` as a `Series`; every value must be above 1.

`gamma`
: The interfacial energy in J/m²: a number, or a `Series` that gives one value per lane.

`molecular_volume`
: The volume of one molecule in m³: a number, or a `Series` that gives one value per lane.

`temperature`
: The temperature in K: a number, or a `Series` that gives one value per lane.

## Returns

The barrier in J, a `Series` of the shape of `supersaturation`.

## Errors

Raises `pluss::Error` (message beginning `natsci::crystallization::nucleation_barrier`) when a supersaturation is at or below 1.

## Practical Examples

### Example 1

The barrier of the water droplet in units of {math}`k_BT`: 177 at S = 2, 39 at S = 4.4 and 20 at S = 8, falling steeply with the supersaturation.

<!-- example: natsci/reference/crystallization/nucleation_barrier_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto s = pluss::series::make({2.0, 4.4, 8.0});
  out.writeln("barrier / kT =", flat(cr::nucleation_barrier(s, gamma, volume, temperature).div(kb * temperature)));
}
```

Output

```text
barrier / kT = [176.96, 38.73, 19.66]
```
<!-- /example -->

### Example 2

The barrier is {math}`\tfrac43\pi\gamma r^{*2}`: the two ways of finding it agree to rounding.

<!-- example: natsci/reference/crystallization/nucleation_barrier_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto s = pluss::series::make({2.0, 4.4, 8.0});
  const auto g = cr::nucleation_barrier(s, gamma, volume, temperature);
  const auto r = cr::critical_radius(s, gamma, volume, temperature);
  out.writeln("barrier (J) =", flat(g));
  out.writeln("4 pi gamma r*^2 / 3 (J) =", flat(r.square().mul(4.0 * std::numbers::pi * gamma / 3.0)));
}
```

Output

```text
barrier (J) = [7.15873e-19, 1.56683e-19, 7.95414e-20]
4 pi gamma r*^2 / 3 (J) = [7.15873e-19, 1.56683e-19, 7.95414e-20]
```
<!-- /example -->

### Example 3

The barrier is proportional to {math}`1/(\ln S)^2`, so doubling {math}`\ln S` divides it by four.

<!-- example: natsci/reference/crystallization/nucleation_barrier_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto s = pluss::series::make({2.0, 4.0, 16.0});
  const auto g = flat(cr::nucleation_barrier(s, gamma, volume, temperature));
  out.writeln("barrier ratios =", g[0] / g[1], g[1] / g[2], " expected 4 for S = 2, 4, 16 (ln S = 1, 2, 4 times ln 2)");
}
```

Output

```text
barrier ratios = 4.000 4.000  expected 4 for S = 2, 4, 16 (ln S = 1, 2, 4 times ln 2)
```
<!-- /example -->

### Example 4

A supersaturation of 1 or below is refused.

<!-- example: natsci/reference/crystallization/nucleation_barrier_4.cpp -->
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
  try {
    cr::nucleation_barrier(pluss::series::make({0.5}), gamma, volume, temperature);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::crystallization::nucleation_barrier: the supersaturation must be greater than 1 (a solution at or below saturation has no critical nucleus)
```
<!-- /example -->

## See Also

- [`cr::critical_radius`](critical_radius.md) is the size of that nucleus.
- [`cr::nucleation_rate`](nucleation_rate.md) turns the barrier into a rate.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="critical_radius.html">
    <span class="label">Previous</span>
    <span class="title">critical_radius</span>
  </a>
  <a class="next-link" href="nucleation_rate.html">
    <span class="label">Next</span>
    <span class="title">nucleation_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
