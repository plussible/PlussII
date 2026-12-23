# `cr::nucleation_rate`

[Back to Crystallization](../crystallization.md)

The rate of formation of nuclei per volume and time.

## Signature

```cpp
pluss::Series cr::nucleation_rate(
    const pluss::Series& supersaturation,
    const dynamics::Coeff& prefactor,
    const dynamics::Coeff& gamma,
    const dynamics::Coeff& molecular_volume,
    const dynamics::Coeff& temperature);
```

## What It Does

The rate {math}`J = A\exp(-\Delta G^*/k_BT)` of formation of supercritical nuclei, per unit volume and time, with the barrier of [`cr::nucleation_barrier`](nucleation_barrier.md) and the prefactor {math}`A`. The rate is negligible below a threshold of supersaturation and then rises through many orders of magnitude within a narrow range, which is why a solution can be held supersaturated for a long time and then freeze almost at once.

## Parameters

`supersaturation`
: The ratio {math}`S` as a `Series`; every value must be above 1.

`prefactor`
: The prefactor {math}`A`, in nuclei per m³ per s: a number, or a `Series` that gives one value per lane.

`gamma`
: The interfacial energy in J/m²: a number, or a `Series` that gives one value per lane.

`molecular_volume`
: The volume of one molecule in m³: a number, or a `Series` that gives one value per lane.

`temperature`
: The temperature in K: a number, or a `Series` that gives one value per lane.

## Returns

The rate in nuclei per m³ per s, a `Series` of the shape of `supersaturation`.

## Errors

Raises `pluss::Error` (message beginning `natsci::crystallization::nucleation_barrier`) when a supersaturation is at or below 1.

## Practical Examples

### Example 1

The rate of the water droplets with {math}`A = 10^{30}` per m³ per s at supersaturations of 3 to 6: it rises by 19 orders of magnitude, from 0.25 to {math}`3\times10^{18}` per m³ per s.

<!-- example: natsci/reference/crystallization/nucleation_rate_1.cpp -->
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
  const auto s = pluss::series::make({3.0, 4.0, 5.0, 6.0});
  out.writeln("rate =", flat(cr::nucleation_rate(s, 1e30, gamma, volume, temperature)));
}
```

Output

```text
rate = [2.549e-01, 6.115e+10, 5.557e+15, 3.150e+18]
```
<!-- /example -->

### Example 2

The logarithm of the rate is the logarithm of the prefactor minus the barrier over {math}`k_BT`.

<!-- example: natsci/reference/crystallization/nucleation_rate_2.cpp -->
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
  const auto s = pluss::series::make({4.0, 5.0});
  const auto j = cr::nucleation_rate(s, 1e30, gamma, volume, temperature);
  const auto g = cr::nucleation_barrier(s, gamma, volume, temperature).div(kb * temperature);
  out.writeln("ln J =", flat(j.log()), " ln A - barrier / kT =", flat(g.neg().add(std::log(1e30))));
}
```

Output

```text
ln J = [24.8365, 36.2539]  ln A - barrier / kT = [24.8365, 36.2539]
```
<!-- /example -->

### Example 3

The supersaturation at which one nucleus forms per cubic metre per second: found by scanning the rate over a fine range of S.

<!-- example: natsci/reference/crystallization/nucleation_rate_3.cpp -->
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
  const auto s = pluss::series::arange(0, 2001, 1, f64).mul(0.001).add(3.0);
  const auto j = cr::nucleation_rate(s, 1e30, gamma, volume, temperature);
  const auto below = j.lt(1.0).to(f64);
  out.writeln("smallest S with J >= 1 per m^3 per s =", 3.0 + 0.001 * flat(below.sum())[0], " (rate at S = 3 is far below 1, at S = 5 far above)");
  out.writeln("rate at that supersaturation =", flat(cr::nucleation_rate(pluss::series::make({3.0 + 0.001 * flat(below.sum())[0]}), 1e30, gamma, volume, temperature))[0]);
}
```

Output

```text
smallest S with J >= 1 per m^3 per s = 3.033  (rate at S = 3 is far below 1, at S = 5 far above)
rate at that supersaturation = 1.015
```
<!-- /example -->

### Example 4

The rate at three temperatures for the same supersaturation of 5, with `temperature` as a `Series`.

<!-- example: natsci/reference/crystallization/nucleation_rate_4.cpp -->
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
  const auto s = pluss::series::full({3}, 5.0, f64);
  const auto t = pluss::series::make({250.0, 293.0, 340.0});
  out.writeln("rate =", flat(cr::nucleation_rate(s, 1e30, gamma, volume, t)));
}
```

Output

```text
rate = [1.126e+07, 5.557e+15, 7.533e+20]
```
<!-- /example -->

### Example 5

The rate needs a supersaturation above 1.

<!-- example: natsci/reference/crystallization/nucleation_rate_5.cpp -->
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
    cr::nucleation_rate(pluss::series::make({1.0}), 1e30, gamma, volume, temperature);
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

- [`cr::nucleation_barrier`](nucleation_barrier.md) is the exponent.
- [`cr::jmak_fraction`](jmak_fraction.md) turns a nucleation rate into a transformed fraction.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nucleation_barrier.html">
    <span class="label">Previous</span>
    <span class="title">nucleation_barrier</span>
  </a>
  <a class="next-link" href="jmak_fraction.html">
    <span class="label">Next</span>
    <span class="title">jmak_fraction</span>
  </a>
</div>
<!-- apiref:nav:end -->
