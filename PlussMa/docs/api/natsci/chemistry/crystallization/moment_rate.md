# `cr::moment_rate`

[Back to Crystallization](../crystallization.md)

The rates of change of the moment equations of a continuous crystallizer.

## Signature

```cpp
pluss::Series cr::moment_rate(
    const pluss::Series& state,
    const cr::Msmpr& p);
```

## What It Does

The right-hand side of the moment equations of a mixed-suspension mixed-product-removal crystallizer with growth independent of size: {math}`\dot c = (c_{in}-c)/\tau - 3\rho_ck_vG\mu_2`, {math}`\dot\mu_0 = B - \mu_0/\tau` and {math}`\dot\mu_j = jG\mu_{j-1} - \mu_j/\tau` for {math}`j = 1, 2, 3`, where {math}`\mu_j` is the moment of order {math}`j` of the crystal size distribution, {math}`G = k_g(c-c_{sat})^g` the growth rate and {math}`B = k_b(c-c_{sat})^b\mu_3^j` the birth rate. It is the function to integrate (for instance with `dynamics::simulate`) to follow a start-up or a disturbance; at the steady state of [`cr::steady_state`](steady_state.md) it is zero.

`cr::Msmpr` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `residence_time` | `Coeff` | 1 | The mean residence time {math}`\tau` of the crystals and the liquor, in s; the mean size is {math}`G\tau`. |
| `feed_concentration` | `Coeff` | 1 | The solute concentration {math}`c_{in}` of the feed, in kg/m³. |
| `saturation` | `Coeff` | 0 | The saturation concentration {math}`c_{sat}`, in kg/m³; there is no growth or birth at or below it. |
| `growth_constant` | `Coeff` | 1 | The constant {math}`k_g` of the growth rate {math}`G = k_g(c-c_{sat})^g`, in m/s per (kg/m³)^g. |
| `growth_order` | `Coeff` | 1 | The exponent {math}`g` of the growth rate. |
| `nucleation_constant` | `Coeff` | 1 | The constant {math}`k_b` of the birth rate {math}`B = k_b(c-c_{sat})^b\mu_3^j`. |
| `nucleation_order` | `Coeff` | 1 | The exponent {math}`b` of the supersaturation in the birth rate. |
| `magma_order` | `double` | 1 | The exponent {math}`j` of the third moment (the crystal volume) in the birth rate; the closed-form steady state needs 1. |
| `crystal_density` | `Coeff` | 1 | The density {math}`\rho_c` of the crystals, in kg/m³. |
| `shape_factor` | `Coeff` | 1 | The volume shape factor {math}`k_v`: a crystal of size {math}`L` has the volume {math}`k_vL^3`. |

## Parameters

`state`
: The state `[c, mu0, mu1, mu2, mu3]` as a `Series` whose last axis has 5 entries; leading axes are lanes. The concentration is in kg/m³ and the moments in m^j per m³.

`p`
: The `cr::Msmpr` parameters of the crystallizer (table above). Its `Coeff` fields can hold a `Series` for lanes.

## Returns

The rates of change, a `Series` of the shape of `state`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

At the closed-form steady state every rate is zero to rounding: the concentration, the four moments and the birth rate fit together.

<!-- example: natsci/reference/crystallization/moment_rate_1.cpp -->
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
  const auto tau = 600.0;
  std::vector<pluss::Series> m;
  for (int j = 0; j <= 3; ++j)
    m.push_back(cr::steady_moment(s.n0, s.growth, tau, j).unsqueeze(0));
  const auto state = s.concentration.unsqueeze(0).unite(m, 0);
  const auto rate = cr::moment_rate(state, p);
  out.writeln("state =", flat(state));
  out.writeln("rate  =", flat(rate));
}
```

Output

```text
state = [2.106e+00, 1.849e+09, 1.181e+05, 1.510e+01, 2.894e-03]
rate  = [-4.337e-18, 3.260e-09, 2.274e-13, 3.469e-17, 5.082e-21]
```
<!-- /example -->

### Example 2

A start-up from the feed liquor at 5 kg/m³ with a few seed crystals: the concentration is at the feed value, so its rate is only the tiny growth term, and the number of crystals falls at {math}`\mu_0/\tau` = 167 per m³ per s because the seeds are washed out faster than new ones are born.

<!-- example: natsci/reference/crystallization/moment_rate_2.cpp -->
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
  const auto state = pluss::series::make({5.0, 1e5, 1e-1, 1e-6, 1e-12});
  out.writeln("rate =", flat(cr::moment_rate(state, p)));
}
```

Output

```text
rate = [-9.000e-09, -1.666e+02, 2.998e-01, 5.983e-07, 8.998e-12]
```
<!-- /example -->

### Example 3

Two crystallizers in one call, with residence times of 600 s and 1200 s: the state has a leading lane axis and the parameters are `Series`.

<!-- example: natsci/reference/crystallization/moment_rate_3.cpp -->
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
  auto p = crystallizer();
  p.residence_time = pluss::series::make({600.0, 1200.0});
  const auto state = pluss::series::make({{3.0, 1e6, 1e1, 1e-3, 1e-9}, {3.0, 1e6, 1e1, 1e-3, 1e-9}});
  const auto rate = cr::moment_rate(state, p);
  out.writeln("shape =", rate.sizes());
  out.writeln("rate of the number of crystals =", flat(rate.select(1, 1)), " rate of the concentration =", flat(rate.select(1, 0)));
}
```

Output

```text
shape = [2, 5]
rate of the number of crystals = [-1.657e+03, -8.233e+02]  rate of the concentration = [3.330e-03, 1.664e-03]
```
<!-- /example -->

### Example 4

Integration with `dynamics::simulate` from the steady state with the third moment increased by 10%: the birth rate rises, the concentration falls, and the system relaxes back toward the steady state; the printed deviation of the third moment is shown at 5, 10 and 20 residence times.

<!-- example: natsci/reference/crystallization/moment_rate_4.cpp -->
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
  const auto p = crystallizer();
  const auto s = cr::steady_state(one, p);
  std::vector<pluss::Series> m;
  for (int j = 0; j <= 3; ++j)
    m.push_back(cr::steady_moment(s.n0, s.growth, 600.0, j).unsqueeze(0));
  const auto steady = s.concentration.unsqueeze(0).unite(m, 0);
  auto start = steady.mul(pluss::series::make({1.0, 1.0, 1.0, 1.0, 1.1}));
  const dynamics::RateFn rate = [&](const pluss::Series &y) { return cr::moment_rate(y, p); };
  double t = 0.0;
  for (const double stop : {3000.0, 6000.0, 12000.0}) {
    start = dynamics::simulate(rate, start, t, stop, 2000);
    t = stop;
    out.writeln("t / tau =", stop / 600.0, " relative deviation of mu3 =", flat(start.select(0, 4).div(steady.select(0, 4)).sub(1.0))[0]);
  }
}
```

Output

```text
t / tau = 5.00000e+00  relative deviation of mu3 = 7.09074e-04
t / tau = 1.00000e+01  relative deviation of mu3 = 4.83149e-06
t / tau = 2.00000e+01  relative deviation of mu3 = 2.08679e-10
```
<!-- /example -->

## See Also

- [`cr::steady_state`](steady_state.md) is where the rates vanish.
- [`cr::pbe_rate`](pbe_rate.md) gives the same crystallizer with the full size distribution.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="avrami_fit.html">
    <span class="label">Previous</span>
    <span class="title">avrami_fit</span>
  </a>
  <a class="next-link" href="steady_state.html">
    <span class="label">Next</span>
    <span class="title">steady_state</span>
  </a>
</div>
<!-- apiref:nav:end -->
