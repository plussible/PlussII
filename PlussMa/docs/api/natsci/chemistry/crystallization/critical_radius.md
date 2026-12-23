# `cr::critical_radius`

[Back to Crystallization](../crystallization.md)

The radius of the critical nucleus of classical nucleation theory.

## Signature

```cpp
pluss::Series cr::critical_radius(
    const pluss::Series& supersaturation,
    const dynamics::Coeff& gamma,
    const dynamics::Coeff& molecular_volume,
    const dynamics::Coeff& temperature);
```

## What It Does

The radius {math}`r^* = 2\gamma v/(k_BT\ln S)` at which a new cluster is as likely to grow as to dissolve, for the supersaturation ratio {math}`S` (the concentration over the saturation concentration, or the vapour pressure over the equilibrium one), the interfacial energy {math}`\gamma`, the molecular volume {math}`v` and the temperature. A cluster smaller than {math}`r^*` shrinks; a larger one grows. The radius falls as the supersaturation rises.

## Parameters

`supersaturation`
: The ratio {math}`S` as a `Series` of any shape; every value must be above 1.

`gamma`
: The interfacial energy between the cluster and the medium, in J/m²: a number, or a `Series` that gives one value per lane.

`molecular_volume`
: The volume of one molecule in the cluster, in m³: a number, or a `Series` that gives one value per lane.

`temperature`
: The temperature in K: a number, or a `Series` that gives one value per lane.

## Returns

The critical radius in m, a `Series` of the shape of `supersaturation`.

## Errors

Raises `pluss::Error` (message beginning `natsci::crystallization::critical_radius`) when a supersaturation is at or below 1.

## Practical Examples

### Example 1

Water droplets from vapour at 293 K at supersaturations 2, 4.4 and 8: the critical radius falls from 1.5 nm to 0.51 nm; at S = 4.4 it is {math}`7.2\times10^{-10}` m.

<!-- example: natsci/reference/crystallization/critical_radius_1.cpp -->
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
  const auto s = pluss::series::make({2.0, 4.4, 8.0});
  out.writeln("critical radius (nm) =", flat(cr::critical_radius(s, gamma, volume, temperature).mul(1e9)));
  out.writeln("2 gamma v / (k T ln S) (nm) =", flat(s.log().mul(kb * temperature).reciprocal().mul(2.0 * gamma * volume).mul(1e9)));
}
```

Output

```text
critical radius (nm) = [1.541, 0.721, 0.514]
2 gamma v / (k T ln S) (nm) = [1.541, 0.721, 0.514]
```
<!-- /example -->

### Example 2

The radius is inversely proportional to {math}`\ln S`: the product of the radius and {math}`\ln S` is the same at every supersaturation.

<!-- example: natsci/reference/crystallization/critical_radius_2.cpp -->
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
  const auto s = pluss::series::make({1.5, 3.0, 6.0, 12.0});
  const auto r = cr::critical_radius(s, gamma, volume, temperature);
  out.writeln("r* ln S (m) =", flat(r.mul(s.log())));
}
```

Output

```text
r* ln S (m) = [1.068e-09, 1.068e-09, 1.068e-09, 1.068e-09]
```
<!-- /example -->

### Example 3

Lanes: three temperatures at one supersaturation, with `temperature` as a `Series`. The radius is inversely proportional to the temperature.

<!-- example: natsci/reference/crystallization/critical_radius_3.cpp -->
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
  const auto s = pluss::series::full({3}, 4.0, f64);
  const auto t = pluss::series::make({250.0, 300.0, 350.0});
  const auto r = cr::critical_radius(s, gamma, volume, t);
  out.writeln("critical radius (nm) =", flat(r.mul(1e9)), " r T (nm K) =", flat(r.mul(t).mul(1e9)));
}
```

Output

```text
critical radius (nm) = [0.903, 0.752, 0.645]  r T (nm K) = [225.707, 225.707, 225.707]
```
<!-- /example -->

### Example 4

A solution at or below saturation has no critical nucleus.

<!-- example: natsci/reference/crystallization/critical_radius_4.cpp -->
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
    cr::critical_radius(pluss::series::make({0.8, 1.0, 2.0}), gamma, volume, temperature);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::crystallization::critical_radius: the supersaturation must be greater than 1 (a solution at or below saturation has no critical nucleus)
```
<!-- /example -->

## See Also

- [`cr::nucleation_barrier`](nucleation_barrier.md) is the free energy of that cluster.
- [`cr::nucleation_rate`](nucleation_rate.md) is the rate at which such clusters form.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="nucleation_barrier.html">
    <span class="label">Next</span>
    <span class="title">nucleation_barrier</span>
  </a>
</div>
<!-- apiref:nav:end -->
