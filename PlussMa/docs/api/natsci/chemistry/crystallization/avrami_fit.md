# `cr::avrami_fit`

[Back to Crystallization](../crystallization.md)

The Avrami exponent and rate constant from measured transformed fractions.

## Signature

```cpp
cr::AvramiFit cr::avrami_fit(
    const pluss::Series& t,
    const pluss::Series& x);
```

## What It Does

Fits the Avrami plot, {math}`\ln(-\ln(1-X)) = n\ln t + \ln k`, by least squares over the last axis, and returns the exponent {math}`n` (the slope) and the constant {math}`k` (from the intercept). Give only points with the fraction strictly between 0 and 1: at 0 and at 1 the logarithm is infinite. Each leading axis gives its own fit.

`cr::AvramiFit` with fields:

| Field | Type | Meaning |
|---|---|---|
| `exponent` | `pluss::Series` | The Avrami exponent {math}`n`. |
| `rate` | `pluss::Series` | The rate constant {math}`k`. |

## Parameters

`t`
: The times of the measurements as a `Series` whose last axis holds the points of one transformation; every time must be positive.

`x`
: The transformed fractions at those times, of the same shape, every one strictly between 0 and 1.

## Returns

A `cr::AvramiFit` whose fields have the shape of `t` without its last axis.

## Errors

Raises `pluss::Error` (message beginning `natsci::crystallization::avrami_fit`) when a time is not positive or a fraction is not strictly between 0 and 1.

## Practical Examples

### Example 1

Fractions computed with n = 3 and k = 0.002 are fitted: the exponent and constant come back exactly.

<!-- example: natsci/reference/crystallization/avrami_fit_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto t = pluss::series::make({2.0, 4.0, 6.0, 8.0, 10.0});
  const auto fit = cr::avrami_fit(t, cr::jmak_fraction(t, 2e-3, 3.0));
  out.writeln("n =", fit.exponent.item<double>(), " k =", fit.rate.item<double>());
}
```

Output

```text
n = 3.00000000  k = 0.00200000
```
<!-- /example -->

### Example 2

Two transformations in one call: the first has n = 2, the second n = 4.

<!-- example: natsci/reference/crystallization/avrami_fit_2.cpp -->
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
  const auto t = pluss::series::make({2.0, 4.0, 6.0, 8.0, 10.0});
  const auto a = cr::jmak_fraction(t, 5e-3, 2.0).unsqueeze(0);
  const auto b = cr::jmak_fraction(t, 4e-5, 4.0).unsqueeze(0);
  const auto fit = cr::avrami_fit(t.unsqueeze(0).expand({2, 5}, true), a.unite(std::vector<pluss::Series>{b}, 0));
  out.writeln("n =", flat(fit.exponent), " k =", flat(fit.rate));
}
```

Output

```text
n = [2.000000, 4.000000]  k = [0.005000, 0.000040]
```
<!-- /example -->

### Example 3

Measurements with a small error: the fractions are multiplied by factors that differ by up to 2%, and the exponent comes out near 3 but not equal to it.

<!-- example: natsci/reference/crystallization/avrami_fit_3.cpp -->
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
  const auto t = pluss::series::make({2.0, 4.0, 6.0, 8.0, 10.0});
  const auto x = cr::jmak_fraction(t, 2e-3, 3.0).mul(pluss::series::make({1.02, 0.99, 1.01, 0.98, 1.00}));
  const auto fit = cr::avrami_fit(t, x);
  out.writeln("n =", fit.exponent.item<double>(), " k =", fit.rate.item<double>());
}
```

Output

```text
n = 2.9818  k = 0.0021
```
<!-- /example -->

### Example 4

A point at the end of the transformation, where X = 1, is refused; so is a time of zero.

<!-- example: natsci/reference/crystallization/avrami_fit_4.cpp -->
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
  const auto t = pluss::series::make({1.0, 2.0, 3.0});
  try {
    cr::avrami_fit(t, pluss::series::make({0.2, 0.7, 1.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    cr::avrami_fit(pluss::series::make({0.0, 1.0, 2.0}), pluss::series::make({0.1, 0.3, 0.6}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::crystallization::avrami_fit: every crystallized fraction must lie strictly between 0 and 1 (drop the points at 0 and at 1)
natsci::crystallization::avrami_fit: every time must be positive
```
<!-- /example -->

## See Also

- [`cr::jmak_fraction`](jmak_fraction.md) is the law that is fitted.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="jmak_constant_nucleation_3d.html">
    <span class="label">Previous</span>
    <span class="title">jmak_constant_nucleation_3d</span>
  </a>
  <a class="next-link" href="moment_rate.html">
    <span class="label">Next</span>
    <span class="title">moment_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
