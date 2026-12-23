# `cr::steady_moment`

[Back to Crystallization](../crystallization.md)

A moment of the steady-state crystal size distribution.

## Signature

```cpp
pluss::Series cr::steady_moment(
    const pluss::Series& n0,
    const pluss::Series& growth,
    const dynamics::Coeff& tau,
    int j);
```

## What It Does

The moment {math}`\mu_j = j!\,n_0(G\tau)^{j+1}` of order {math}`j` of the exponential steady-state distribution {math}`n(L) = n_0e^{-L/(G\tau)}`: the total number of crystals {math}`\mu_0 = n_0G\tau = B\tau` per volume, the total length {math}`\mu_1`, the area {math}`\mu_2` and the volume {math}`\mu_3` (all per m³ of suspension, up to the shape factors).

## Parameters

`n0`
: The zero-size density, a `Series`, for instance the `n0` of [`cr::steady_state`](steady_state.md).

`growth`
: The growth rate {math}`G` in m/s, a `Series` of the shape of `n0`.

`tau`
: The residence time in s: a number, or a `Series` that gives one value per lane.

`j`
: The order of the moment, a non-negative integer.

## Returns

The moment as a `Series` of the shape of `n0`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

The number of crystals is the birth rate times the residence time, {math}`\mu_0 = B\tau`.

<!-- example: natsci/reference/crystallization/steady_moment_1.cpp -->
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
  out.writeln("mu0 =", cr::steady_moment(s.n0, s.growth, 600.0, 0).item<double>(), " B tau =", s.nucleation.item<double>() * 600.0);
}
```

Output

```text
mu0 = 1.84879e+09  B tau = 1.84879e+09
```
<!-- /example -->

### Example 2

The four moments of the steady state: each is {math}`j!\,n_0(G\tau)^{j+1}`, so each ratio to the previous one is {math}`jG\tau`.

<!-- example: natsci/reference/crystallization/steady_moment_2.cpp -->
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
  std::vector<double> mu;
  for (int j = 0; j <= 3; ++j)
    mu.push_back(cr::steady_moment(s.n0, s.growth, 600.0, j).item<double>());
  const double mean = s.growth.item<double>() * 600.0;
  out.writeln("mu =", mu[0], mu[1], mu[2], mu[3]);
  out.writeln("mu_j / mu_(j-1) =", mu[1] / mu[0], mu[2] / mu[1], mu[3] / mu[2], " j G tau =", mean, 2.0 * mean, 3.0 * mean);
}
```

Output

```text
mu = 1.8488e+09 1.1813e+05 1.5095e+01 2.8935e-03
mu_j / mu_(j-1) = 6.3894e-05 1.2779e-04 1.9168e-04  j G tau = 6.3894e-05 1.2779e-04 1.9168e-04
```
<!-- /example -->

### Example 3

Against a numerical integral of the density: the moment of order 2 from a sum over a fine grid of sizes agrees with the closed form.

<!-- example: natsci/reference/crystallization/steady_moment_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const auto s = cr::steady_state(one, crystallizer());
  const double mean = s.growth.item<double>() * 600.0;
  const auto l = pluss::series::arange(0, 20001, 1, f64).mul(mean * 20.0 / 20000.0);
  const auto n = cr::exponential_density(l, s.n0, s.growth, 600.0);
  const auto weight = l.square().mul(n);
  const double dl = mean * 20.0 / 20000.0;
  const double trapezoid = (flat(weight.sum())[0] - 0.5 * flat(weight.select(0, 0))[0] - 0.5 * flat(weight.select(0, 20000))[0]) * dl;
  out.writeln("trapezoid sum =", trapezoid, " closed form =", cr::steady_moment(s.n0, s.growth, 600.0, 2).item<double>());
}
```

Output

```text
trapezoid sum = 1.509528e+01  closed form = 1.509529e+01
```
<!-- /example -->

## See Also

- [`cr::steady_state`](steady_state.md) gives the inputs.
- [`cr::exponential_density`](exponential_density.md) is the distribution whose moment it is.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="steady_state.html">
    <span class="label">Previous</span>
    <span class="title">steady_state</span>
  </a>
  <a class="next-link" href="exponential_density.html">
    <span class="label">Next</span>
    <span class="title">exponential_density</span>
  </a>
</div>
<!-- apiref:nav:end -->
