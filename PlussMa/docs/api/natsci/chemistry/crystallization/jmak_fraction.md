# `cr::jmak_fraction`

[Back to Crystallization](../crystallization.md)

The Johnson-Mehl-Avrami-Kolmogorov transformed fraction.

## Signature

```cpp
pluss::Series cr::jmak_fraction(
    const pluss::Series& t,
    const dynamics::Coeff& k,
    const dynamics::Coeff& n);
```

## What It Does

The fraction {math}`X = 1 - e^{-kt^n}` of a material that has transformed (crystallised) by the time {math}`t`, when nuclei form and grow at random and the grown regions overlap. It rises from 0 in an S-shaped curve, reaching one half at {math}`t_{1/2} = (\ln 2/k)^{1/n}`. The exponent {math}`n` tells the mechanism: 4 for nuclei that form at a constant rate and grow in three dimensions, 3 when all nuclei are present at the start; the Avrami plot {math}`\ln(-\ln(1-X))` against {math}`\ln t` is a straight line of slope {math}`n`.

## Parameters

`t`
: The times as a `Series` of any shape, not negative.

`k`
: The rate constant, in s to the power of minus {math}`n`: a number, or a `Series` that gives one value per lane.

`n`
: The Avrami exponent: a number, or a `Series` that gives one value per lane.

## Returns

The transformed fraction between 0 and 1, a `Series` of the shape of `t`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

The curve for n = 3 and k = 0.001 per s³ at five times: one half at {math}`t_{1/2} = (\ln2/k)^{1/3}` = 8.85 s.

<!-- example: natsci/reference/crystallization/jmak_fraction_1.cpp -->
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
  const auto t = pluss::series::make({2.0, 5.0, 8.85, 12.0, 20.0});
  out.writeln("X =", flat(cr::jmak_fraction(t, 1e-3, 3.0)));
  out.writeln("half time =", std::pow(std::log(2.0) / 1e-3, 1.0 / 3.0));
}
```

Output

```text
X = [0.0080, 0.1175, 0.5000, 0.8224, 0.9997]
half time = 8.8500
```
<!-- /example -->

### Example 2

The half time for three exponents with the same k: the higher the exponent, the later and the sharper the transformation.

<!-- example: natsci/reference/crystallization/jmak_fraction_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto n = pluss::series::make({1.0, 2.0, 4.0});
  const auto half = pluss::series::make({std::log(2.0) / 1e-3, std::pow(std::log(2.0) / 1e-3, 0.5), std::pow(std::log(2.0) / 1e-3, 0.25)});
  out.writeln("X at the half times =", flat(cr::jmak_fraction(half, 1e-3, n)));
}
```

Output

```text
X at the half times = [0.50000, 0.50000, 0.50000]
```
<!-- /example -->

### Example 3

The Avrami plot is a straight line of slope n: the logarithm of {math}`-\ln(1-X)` at two times differs by n times the difference of the logarithms of the times.

<!-- example: natsci/reference/crystallization/jmak_fraction_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto t = pluss::series::make({10.0, 20.0});
  const auto x = cr::jmak_fraction(t, 2e-6, 4.0);
  const auto y = x.neg().add(1.0).log().neg().log();
  out.writeln("slope =", (flat(y)[1] - flat(y)[0]) / std::log(2.0), " ln k =", flat(y)[0] - 4.0 * std::log(10.0), " expected", std::log(2e-6));
}
```

Output

```text
slope = 4.00000  ln k = -13.12236  expected -13.12236
```
<!-- /example -->

### Example 4

Many lanes at once: three rate constants at the same time.

<!-- example: natsci/reference/crystallization/jmak_fraction_4.cpp -->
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
  const auto k = pluss::series::make({1e-4, 1e-3, 1e-2});
  out.writeln("X at t = 10 s with n = 3 =", flat(cr::jmak_fraction(pluss::series::full({3}, 10.0, f64), k, 3.0)));
}
```

Output

```text
X at t = 10 s with n = 3 = [0.0952, 0.6321, 1.0000]
```
<!-- /example -->

## See Also

- [`cr::jmak_constant_nucleation_3d`](jmak_constant_nucleation_3d.md) gives `k` from a nucleation rate and a growth speed.
- [`cr::avrami_fit`](avrami_fit.md) finds `k` and `n` from measured fractions.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nucleation_rate.html">
    <span class="label">Previous</span>
    <span class="title">nucleation_rate</span>
  </a>
  <a class="next-link" href="jmak_constant_nucleation_3d.html">
    <span class="label">Next</span>
    <span class="title">jmak_constant_nucleation_3d</span>
  </a>
</div>
<!-- apiref:nav:end -->
