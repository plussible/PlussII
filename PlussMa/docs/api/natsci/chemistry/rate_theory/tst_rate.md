# `rt::tst_rate`

[Back to Rate theory](../rate_theory.md)

The rate constant of transition-state theory from partition functions.

## Signature

```cpp
pluss::Series rt::tst_rate(
    const pluss::Series& q_transition,
    const pluss::Series& q_reactants,
    const pluss::Series& e0,
    const pluss::Series& temperature,
    const dynamics::Coeff& kappa = 1.0);
```

## What It Does

The rate constant {math}`k = \kappa(k_BT/h)(Q^\ddagger/Q_R)e^{-E_0/RT}` from the partition function {math}`Q^\ddagger` of the transition state (without the reaction coordinate), the partition function {math}`Q_R` of the reactants and the barrier {math}`E_0` including zero-point energies, in J/mol. The partition functions are built from [`rt::translational_per_volume`](translational_per_volume.md), the rotational ones and [`rt::vibrational`](vibrational.md); their ratio carries the units (m³ per molecule to the power of the molecularity minus one) of the rate constant. It is the same rate as [`rt::eyring_rate`](eyring_rate.md) with {math}`\Delta G^\ddagger = E_0 - RT\ln(Q^\ddagger/Q_R)`.

## Parameters

`q_transition`
: The partition function of the transition state, a `Series`.

`q_reactants`
: The partition function of the reactants (the product of those of the separate molecules), a `Series` that broadcasts with `q_transition`.

`e0`
: The barrier height in J/mol from the lowest reactant level to the lowest transition-state level, a `Series`.

`temperature`
: The temperatures in K, a `Series`.

`kappa`
: The transmission coefficient: a number, or a `Series` that gives one value per lane.

## Returns

The rate constant, a `Series` of the broadcast shape, in s⁻¹ for a unimolecular reaction.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

With {math}`Q^\ddagger/Q_R = e^{\Delta S^\ddagger/R}` and {math}`E_0 = \Delta H^\ddagger` the rate equals the Eyring rate with {math}`\Delta G^\ddagger = \Delta H^\ddagger - T\Delta S^\ddagger`, here for 70 kJ/mol and {math}`-20` J/(mol K).

<!-- example: natsci/reference/rate_theory/tst_rate_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto t = pluss::series::make({300.0, 400.0, 500.0});
  const auto ratio = pluss::series::full({3}, -20.0 / gas, f64).exp();
  const auto k = rt::tst_rate(ratio, pluss::series::ones({3}, f64), pluss::series::full({3}, 70000.0, f64), t);
  const auto dg = t.mul(20.0).add(70000.0);
  out.writeln("tst_rate =", flat(k), " eyring_rate =", flat(rt::eyring_rate(dg, t)));
}
```

Output

```text
tst_rate = [3.65958e-01, 5.43665e+02, 4.57528e+04]  eyring_rate = [3.65958e-01, 5.43665e+02, 4.57528e+04]
```
<!-- /example -->

### Example 2

Partition functions from the vibrations: a reactant with the modes 300, 600, 1200 and 1800 cm⁻¹ and a transition state that has lost the 1800 cm⁻¹ mode to the reaction coordinate and gained a loose mode of 150 cm⁻¹; barrier 60 kJ/mol. The rate follows an Arrhenius law, and the ratio of partition functions raises the pre-exponential factor above {math}`k_BT/h`.

<!-- example: natsci/reference/rate_theory/tst_rate_2.cpp -->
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
  const auto t = pluss::series::make({300.0, 400.0, 500.0});
  const auto reactant = pluss::series::make({{300.0, 600.0, 1200.0, 1800.0}, {300.0, 600.0, 1200.0, 1800.0}, {300.0, 600.0, 1200.0, 1800.0}});
  const auto transition = pluss::series::make({{300.0, 600.0, 1200.0, 150.0}, {300.0, 600.0, 1200.0, 150.0}, {300.0, 600.0, 1200.0, 150.0}});
  const auto qr = rt::vibrational(reactant, t), qt = rt::vibrational(transition, t);
  const auto k = rt::tst_rate(qt, qr, pluss::series::full({3}, 60000.0, f64), t);
  out.writeln("Q ratio =", flat(qt.div(qr)));
  out.writeln("k =", flat(k), " kT/h exp(-E0/RT) =", flat(rt::eyring_rate(pluss::series::full({3}, 60000.0, f64), t)));
}
```

Output

```text
Q ratio = [1.9492e+00, 2.3945e+00, 2.8366e+00]
k = [4.3558e+02, 2.9178e+05, 1.5943e+07]  kT/h exp(-E0/RT) = [2.2347e+02, 1.2186e+05, 5.6203e+06]
```
<!-- /example -->

### Example 3

A transmission coefficient from the Wigner correction (imaginary wavenumber 1200 cm⁻¹) as a `Series`: it multiplies the rate.

<!-- example: natsci/reference/rate_theory/tst_rate_3.cpp -->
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
  const auto t = pluss::series::make({250.0, 350.0});
  const auto q = pluss::series::ones({2}, f64);
  const auto e0 = pluss::series::full({2}, 50000.0, f64);
  const auto kappa = rt::wigner(pluss::series::full({2}, 1200.0, f64), t);
  out.writeln("kappa =", flat(kappa), " k =", flat(rt::tst_rate(q, q, e0, t, kappa)), " k / k(kappa = 1) =", flat(rt::tst_rate(q, q, e0, t, kappa).div(rt::tst_rate(q, q, e0, t))));
}
```

Output

```text
kappa = [2.9873e+00, 2.0139e+00]  k = [5.5631e+02, 5.0698e+05]  k / k(kappa = 1) = [2.9873e+00, 2.0139e+00]
```
<!-- /example -->

## See Also

- [`rt::eyring_rate`](eyring_rate.md) from a free energy.
- [`rt::high_pressure_limit`](high_pressure_limit.md) is the same rate from a microcanonical calculation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eyring_rate.html">
    <span class="label">Previous</span>
    <span class="title">eyring_rate</span>
  </a>
  <a class="next-link" href="wigner.html">
    <span class="label">Next</span>
    <span class="title">wigner</span>
  </a>
</div>
<!-- apiref:nav:end -->
