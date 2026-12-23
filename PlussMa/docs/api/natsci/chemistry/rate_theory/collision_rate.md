# `rt::collision_rate`

[Back to Rate theory](../rate_theory.md)

The rate constant of hard-sphere collision theory.

## Signature

```cpp
pluss::Series rt::collision_rate(
    const dynamics::Coeff& sigma,
    const dynamics::Coeff& reduced_mass,
    const dynamics::Coeff& activation_energy,
    const pluss::Series& temperature,
    const dynamics::Coeff& steric = 1.0);
```

## What It Does

The bimolecular rate constant {math}`k = P\sigma\sqrt{8k_BT/\pi\mu}\,N_Ae^{-E_a/RT}` of collision theory: the cross-section {math}`\sigma` times the mean relative speed, per mole, times the fraction of collisions with enough energy, times a steric factor {math}`P` for the fraction with the right orientation. The unit is m³ mol⁻¹ s⁻¹. It gives the upper limit of a gas-phase rate constant ({math}`P = 1`) and, as the steric factor, a measure of how much the real rate falls below it.

## Parameters

`sigma`
: The reactive cross-section in m², {math}`\pi d^2` for the sum {math}`d` of the two radii: a number, or a `Series` that gives one value per lane.

`reduced_mass`
: The reduced mass {math}`m_Am_B/(m_A+m_B)` in kg: a number, or a `Series` that gives one value per lane.

`activation_energy`
: The threshold energy in J/mol: a number, or a `Series` that gives one value per lane.

`temperature`
: The temperatures in K, a `Series`.

`steric`
: The steric factor {math}`P`: a number, or a `Series` that gives one value per lane.

## Returns

The rate constant in m³ mol⁻¹ s⁻¹, a `Series` of the broadcast shape.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

Two argon atoms ({math}`d = 0.36` nm, so {math}`\sigma = \pi d^2`; reduced mass half the mass) at 300 K without a barrier: the collision rate constant is {math}`1.4\times10^8` m³ mol⁻¹ s⁻¹, {math}`1.4\times10^{11}` L mol⁻¹ s⁻¹.

<!-- example: natsci/reference/rate_theory/collision_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.sci(4));
  const double sigma = std::numbers::pi * 0.36e-9 * 0.36e-9, mu = 0.5 * 39.948 * 1.66053906660e-27;
  const double k = flat(rt::collision_rate(sigma, mu, 0.0, pluss::series::make({300.0})))[0];
  out.writeln("k (m^3/mol/s) =", k, " k (L/mol/s) =", k * 1000.0);
  out.writeln("explicit =", sigma * std::sqrt(8.0 * kb * 300.0 / (std::numbers::pi * mu)) * avogadro);
}
```

Output

```text
k (m^3/mol/s) = 1.3827e+08  k (L/mol/s) = 1.3827e+11
explicit = 1.3827e+08
```
<!-- /example -->

### Example 2

The Arrhenius factor: with an activation energy of 50 kJ/mol the rate constant rises by {math}`\sqrt{T_2/T_1}e^{(E_a/R)(1/T_1-1/T_2)}` from 300 to 400 K.

<!-- example: natsci/reference/rate_theory/collision_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.sci(4));
  const double sigma = std::numbers::pi * 0.36e-9 * 0.36e-9, mu = 0.5 * 39.948 * 1.66053906660e-27;
  const auto k = flat(rt::collision_rate(sigma, mu, 50000.0, pluss::series::make({300.0, 400.0})));
  out.writeln("k =", k[0], k[1], " ratio =", k[1] / k[0], " expected =", std::sqrt(400.0 / 300.0) * std::exp(50000.0 / gas * (1.0 / 300.0 - 1.0 / 400.0)));
}
```

Output

```text
k = 2.7234e-01 4.7205e+01  ratio = 1.7333e+02  expected = 1.7333e+02
```
<!-- /example -->

### Example 3

A steric factor of 0.01 lowers the rate constant to one hundredth; with `Series` for the factor, a set of values at once.

<!-- example: natsci/reference/rate_theory/collision_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.sci(4));
  const double sigma = std::numbers::pi * 0.36e-9 * 0.36e-9, mu = 0.5 * 39.948 * 1.66053906660e-27;
  const auto p = pluss::series::make({1.0, 0.1, 0.01});
  out.writeln("k =", flat(rt::collision_rate(sigma, mu, 30000.0, pluss::series::full({3}, 500.0, f64), p)));
}
```

Output

```text
k = [1.3111e+05, 1.3111e+04, 1.3111e+03]
```
<!-- /example -->

## See Also

- [`rt::eyring_rate`](eyring_rate.md) is the transition-state form of the same rate.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eyring_fit.html">
    <span class="label">Previous</span>
    <span class="title">eyring_fit</span>
  </a>
  <a class="next-link" href="beyer_swinehart.html">
    <span class="label">Next</span>
    <span class="title">beyer_swinehart</span>
  </a>
</div>
<!-- apiref:nav:end -->
