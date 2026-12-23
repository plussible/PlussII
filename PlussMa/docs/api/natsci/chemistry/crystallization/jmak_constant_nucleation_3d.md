# `cr::jmak_constant_nucleation_3d`

[Back to Crystallization](../crystallization.md)

The JMAK rate constant for constant nucleation and three-dimensional growth.

## Signature

```cpp
double cr::jmak_constant_nucleation_3d(
    double nucleation_rate,
    double growth_speed);
```

## What It Does

The constant {math}`k = \pi IG^3/3` of the transformation law {math}`X = 1 - e^{-kt^4}` for nuclei that form homogeneously at the rate {math}`I` per volume and time and grow as spheres at the constant speed {math}`G`. The exponent of this mechanism is 4. Use it with [`cr::jmak_fraction`](jmak_fraction.md) to predict the transformation from a nucleation rate and a growth speed.

## Parameters

`nucleation_rate`
: The rate {math}`I` of formation of nuclei, per m³ per s.

`growth_speed`
: The speed {math}`G` of the radius of a growing region, in m/s.

## Returns

The constant {math}`k` in s⁻⁴, as a `double`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

A nucleation rate of {math}`10^{6}` per m³ per s and a growth speed of {math}`10^{-6}` m/s: the constant and the half time of the transformation.

<!-- example: natsci/reference/crystallization/jmak_constant_nucleation_3d_1.cpp -->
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
  const double k = cr::jmak_constant_nucleation_3d(1e6, 1e-6);
  out.writeln("k (1/s^4) =", k, " half time (s) =", std::pow(std::log(2.0) / k, 0.25));
}
```

Output

```text
k (1/s^4) = 1.0472e-12  half time (s) = 9.0198e+02
```
<!-- /example -->

### Example 2

The constant grows with the cube of the growth speed: a speed twice as large gives eight times the constant.

<!-- example: natsci/reference/crystallization/jmak_constant_nucleation_3d_2.cpp -->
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
  out.writeln("ratio =", cr::jmak_constant_nucleation_3d(1e6, 2e-6) / cr::jmak_constant_nucleation_3d(1e6, 1e-6));
}
```

Output

```text
ratio = 8.000
```
<!-- /example -->

### Example 3

From rates to a curve: the transformed fraction at four times, using the constant with the exponent 4.

<!-- example: natsci/reference/crystallization/jmak_constant_nucleation_3d_3.cpp -->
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
  const double k = cr::jmak_constant_nucleation_3d(1e6, 1e-6);
  const auto t = pluss::series::make({100.0, 200.0, 300.0, 400.0});
  out.writeln("X =", flat(cr::jmak_fraction(t, k, 4.0)));
}
```

Output

```text
X = [0.0001, 0.0017, 0.0084, 0.0265]
```
<!-- /example -->

## See Also

- [`cr::jmak_fraction`](jmak_fraction.md) uses the constant with `n` = 4.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="jmak_fraction.html">
    <span class="label">Previous</span>
    <span class="title">jmak_fraction</span>
  </a>
  <a class="next-link" href="avrami_fit.html">
    <span class="label">Next</span>
    <span class="title">avrami_fit</span>
  </a>
</div>
<!-- apiref:nav:end -->
