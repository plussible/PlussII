# `cr::exponential_density`

[Back to Crystallization](../crystallization.md)

The exponential steady-state crystal size distribution.

## Signature

```cpp
pluss::Series cr::exponential_density(
    const pluss::Series& size,
    const pluss::Series& n0,
    const pluss::Series& growth,
    const dynamics::Coeff& tau);
```

## What It Does

The density {math}`n(L) = n_0\exp(-L/(G\tau))` of crystals of size {math}`L` in the steady state of a crystallizer with size-independent growth: the number of crystals per m³ of suspension per unit size. It is largest at zero size, where {math}`n_0 = B/G`, and falls by a factor {math}`e` over the mean size {math}`G\tau`.

## Parameters

`size`
: The sizes in m, a `Series`.

`n0`
: The density at zero size, a `Series` that broadcasts with `size`.

`growth`
: The growth rate in m/s, a `Series` that broadcasts with `size`.

`tau`
: The residence time in s: a number, or a `Series` that gives one value per lane.

## Returns

The density as a `Series` of the broadcast shape, per m³ per m.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

The density at the sizes 0, one, two and three mean sizes: it falls by the factor e from each to the next.

<!-- example: natsci/reference/crystallization/exponential_density_1.cpp -->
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
  const double mean = s.growth.item<double>() * 600.0;
  const auto l = pluss::series::make({0.0, mean, 2.0 * mean, 3.0 * mean});
  const auto n = cr::exponential_density(l, s.n0, s.growth, 600.0);
  out.writeln("n =", flat(n));
  out.writeln("n(L) / n(0) =", flat(n.div(s.n0.item<double>())), " e^(-1), e^(-2), e^(-3) =", std::exp(-1.0), std::exp(-2.0), std::exp(-3.0));
}
```

Output

```text
n = [2.8935e+13, 1.0645e+13, 3.9159e+12, 1.4406e+12]
n(L) / n(0) = [1.0000e+00, 3.6788e-01, 1.3534e-01, 4.9787e-02]  e^(-1), e^(-2), e^(-3) = 3.6788e-01 1.3534e-01 4.9787e-02
```
<!-- /example -->

### Example 2

The zero-size density is the birth rate over the growth rate, {math}`n_0 = B/G`.

<!-- example: natsci/reference/crystallization/exponential_density_2.cpp -->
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
  const auto s = cr::steady_state(one, crystallizer());
  const auto n = cr::exponential_density(pluss::series::make({0.0}), s.n0, s.growth, 600.0);
  out.writeln("n(0) =", flat(n)[0], " B / G =", s.nucleation.item<double>() / s.growth.item<double>());
}
```

Output

```text
n(0) = 2.89351e+13  B / G = 2.89351e+13
```
<!-- /example -->

### Example 3

Crystallizers of three residence times on one size axis: with these kinetics the mean size {math}`G\tau` is the same for the three residence times, so the densities at 100 μm are close; they differ through the zero-size density {math}`n_0`.

<!-- example: natsci/reference/crystallization/exponential_density_3.cpp -->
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
  const auto l = pluss::series::make({1e-4});
  const auto n = cr::exponential_density(l, s.n0, s.growth, pluss::series::make({300.0, 600.0, 1200.0}));
  out.writeln("n(100 um) =", flat(n));
}
```

Output

```text
n(100 um) = [5.8268e+12, 6.0495e+12, 6.1608e+12]
```
<!-- /example -->

## See Also

- [`cr::steady_state`](steady_state.md) gives `n0` and `growth`.
- [`cr::steady_moment`](steady_moment.md) integrates it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="steady_moment.html">
    <span class="label">Previous</span>
    <span class="title">steady_moment</span>
  </a>
  <a class="next-link" href="pbe_rate.html">
    <span class="label">Next</span>
    <span class="title">pbe_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
