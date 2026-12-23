# `cr::steady_state`

[Back to Crystallization](../crystallization.md)

The closed-form steady state of a continuous crystallizer.

## Signature

```cpp
cr::SteadyState cr::steady_state(
    const pluss::Series& like,
    const cr::Msmpr& p);
```

## What It Does

The steady state of the crystallizer of [`cr::moment_rate`](moment_rate.md) when the birth rate is proportional to the first power of the third moment (`magma_order` = 1): the supersaturation is {math}`c - c_{sat} = (6k_bk_g^3\tau^4)^{-1/(b+3g)}`, the growth rate {math}`G = k_g(c-c_{sat})^g`, and the birth rate {math}`B = (c_{in}-c)/(6\rho_ck_vG^3\tau^4)`. The crystal size distribution is the exponential {math}`n(L) = n_0e^{-L/(G\tau)}` with the zero-size density {math}`n_0 = B/G` ([`cr::exponential_density`](exponential_density.md)). The parameters can be `Series`, giving one steady state per lane.

`cr::SteadyState` with fields:

| Field | Type | Meaning |
|---|---|---|
| `concentration` | `pluss::Series` | The steady concentration {math}`c`, in kg/m³. |
| `growth` | `pluss::Series` | The growth rate {math}`G`, in m/s. |
| `nucleation` | `pluss::Series` | The birth rate {math}`B`, per m³ per s. |
| `n0` | `pluss::Series` | The zero-size density {math}`B/G`. |

## Parameters

`like`
: A `Series` that sets the dtype and the shape of the result, for instance `pluss::series::zeros({}, ScalarType::Float64)` for one crystallizer or `zeros({lanes})` for several.

`p`
: The `cr::Msmpr` parameters (the table of [`cr::moment_rate`](moment_rate.md)); `magma_order` must be 1.

## Returns

A `cr::SteadyState` whose fields have the shape of `like`.

## Errors

Raises `pluss::Error` (message beginning `natsci: msmpr::steady_state`) when `magma_order` is not 1.

## Practical Examples

### Example 1

The crystallizer of the page's setup, with a feed of 5 kg/m³ and a saturation of 2 kg/m³: the supersaturation is 0.107 kg/m³, the growth rate about 0.1 μm/s and the mean size {math}`G\tau` about 64 μm.

<!-- example: natsci/reference/crystallization/steady_state_1.cpp -->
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
  const auto s = cr::steady_state(one, crystallizer());
  out.writeln("concentration =", s.concentration.item<double>(), " supersaturation =", s.concentration.item<double>() - 2.0);
  out.writeln("growth rate (m/s) =", s.growth.item<double>(), " mean size (m) =", s.growth.item<double>() * 600.0);
  out.writeln("birth rate =", s.nucleation.item<double>(), " n0 =", s.n0.item<double>());
}
```

Output

```text
concentration = 2.1065e+00  supersaturation = 1.0649e-01
growth rate (m/s) = 1.0649e-07  mean size (m) = 6.3894e-05
birth rate = 3.0813e+06  n0 = 2.8935e+13
```
<!-- /example -->

### Example 2

The mass balance: the solute removed from the feed, {math}`c_{in}-c`, equals the mass of crystals in the suspension, {math}`\rho_ck_v\mu_3`.

<!-- example: natsci/reference/crystallization/steady_state_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto s = cr::steady_state(one, crystallizer());
  const auto mu3 = cr::steady_moment(s.n0, s.growth, 600.0, 3);
  out.writeln("c_in - c =", 5.0 - s.concentration.item<double>(), " rho k_v mu3 =", 2000.0 * 0.5 * mu3.item<double>());
}
```

Output

```text
c_in - c = 2.893509  rho k_v mu3 = 2.893509
```
<!-- /example -->

### Example 3

A longer residence time: the supersaturation falls as {math}`\tau^{-4/(b+3g)}`, here {math}`\tau^{-1}`; the growth rate falls in the same ratio, so the mean size {math}`G\tau` is the same for all three. Three times are computed together with a `Series` for `residence_time`.

<!-- example: natsci/reference/crystallization/steady_state_3.cpp -->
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
  p.residence_time = pluss::series::make({300.0, 600.0, 1200.0});
  const auto s = cr::steady_state(pluss::series::zeros({3}, f64), p);
  out.writeln("supersaturation =", flat(s.concentration.sub(2.0)));
  out.writeln("mean size (m) =", flat(s.growth.mul(pluss::series::make({300.0, 600.0, 1200.0}))));
}
```

Output

```text
supersaturation = [2.1298e-01, 1.0649e-01, 5.3245e-02]
mean size (m) = [6.3894e-05, 6.3894e-05, 6.3894e-05]
```
<!-- /example -->

### Example 4

The closed form needs the birth rate to be proportional to the first power of the third moment.

<!-- example: natsci/reference/crystallization/steady_state_4.cpp -->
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
  auto p = crystallizer();
  p.magma_order = 2.0;
  try {
    cr::steady_state(one, p);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: msmpr::steady_state: the closed form needs magma_order = 1
```
<!-- /example -->

## See Also

- [`cr::moment_rate`](moment_rate.md) vanishes at this state.
- [`cr::steady_moment`](steady_moment.md) gives its moments.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="moment_rate.html">
    <span class="label">Previous</span>
    <span class="title">moment_rate</span>
  </a>
  <a class="next-link" href="steady_moment.html">
    <span class="label">Next</span>
    <span class="title">steady_moment</span>
  </a>
</div>
<!-- apiref:nav:end -->
