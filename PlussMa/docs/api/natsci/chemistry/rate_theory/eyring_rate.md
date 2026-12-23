# `rt::eyring_rate`

[Back to Rate theory](../rate_theory.md)

The rate constant of transition-state theory from a free energy of activation.

## Signature

```cpp
pluss::Series rt::eyring_rate(
    const pluss::Series& delta_g,
    const pluss::Series& temperature,
    const dynamics::Coeff& kappa = 1.0,
    double molecularity = 1.0,
    double standard_concentration = 1000.0);
```

## What It Does

The Eyring rate constant {math}`k = \kappa(k_BT/h)\,c_0^{1-m}e^{-\Delta G^\ddagger/RT}` for a reaction of molecularity {math}`m`, from the Gibbs free energy of activation {math}`\Delta G^\ddagger` (in J/mol, referred to the standard concentration {math}`c_0`) and the temperature. The factor {math}`k_BT/h` (6.2×10¹² s⁻¹ at 298 K) is the frequency with which a transition state decays; each 5.7 kJ/mol of free energy changes the rate by a factor of ten at room temperature. The result is in s⁻¹ for a unimolecular step and in m³ mol⁻¹ s⁻¹ (with the default {math}`c_0 = 1000` mol/m³, 1 mol/L) for a bimolecular one. Use [`rt::tst_rate`](tst_rate.md) when the partition functions are known instead.

## Parameters

`delta_g`
: The free energy of activation in J/mol, a `Series` of any shape.

`temperature`
: The temperatures in K, a `Series` that broadcasts with `delta_g`.

`kappa`
: The transmission coefficient, 1 without a correction; a tunnelling factor from [`rt::wigner`](wigner.md) or [`rt::eckart`](eckart.md) goes here: a number, or a `Series` that gives one value per lane.

`molecularity`
: The number of molecules that form the transition state: 1 for isomerisation or decomposition, 2 for a bimolecular reaction.

`standard_concentration`
: The standard concentration in mol/m³ to which `delta_g` refers; the default 1000 is 1 mol/L.

## Returns

The rate constant, a `Series` of the broadcast shape, in (m³/mol)^{m-1} s⁻¹.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

A unimolecular step with {math}`\Delta G^\ddagger = 80` kJ/mol at 298.15 K: {math}`k = (k_BT/h)e^{-\Delta G^\ddagger/RT}` = 0.059 s⁻¹ (half life 12 s).

<!-- example: natsci/reference/rate_theory/eyring_rate_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const double k = flat(rt::eyring_rate(pluss::series::make({80000.0}), pluss::series::make({298.15})))[0];
  out.writeln("k =", k, " explicit =", kb * 298.15 / planck * std::exp(-80000.0 / (gas * 298.15)), " half life (s) =", std::log(2.0) / k);
}
```

Output

```text
k = 0.05996  explicit = 0.05996  half life (s) = 11.55998
```
<!-- /example -->

### Example 2

A factor of ten in the rate for each {math}`RT\ln10` = 5.708 kJ/mol of free energy.

<!-- example: natsci/reference/rate_theory/eyring_rate_2.cpp -->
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
  const auto dg = pluss::series::make({80000.0, 80000.0 + gas * 298.15 * std::log(10.0), 80000.0 + 2.0 * gas * 298.15 * std::log(10.0)});
  const auto k = rt::eyring_rate(dg, pluss::series::full({3}, 298.15, f64));
  out.writeln("k =", flat(k), " ratios =", flat(k.slice(0, 0, 2, 1).div(k.slice(0, 1, 3, 1))));
}
```

Output

```text
k = [5.9961e-02, 5.9961e-03, 5.9961e-04]  ratios = [1.0000e+01, 1.0000e+01]
```
<!-- /example -->

### Example 3

A bimolecular step ({math}`m = 2`): in the default unit of m³ mol⁻¹ s⁻¹ the constant is 10⁻³ of the number that the same free energy gives in L mol⁻¹ s⁻¹; setting the standard concentration to 1 mol/m³ gives the unit directly.

<!-- example: natsci/reference/rate_theory/eyring_rate_3.cpp -->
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
  const auto dg = pluss::series::make({60000.0});
  const auto t = pluss::series::make({298.15});
  out.writeln("m = 2, c0 = 1000 mol/m^3 (m^3/mol/s) =", flat(rt::eyring_rate(dg, t, 1.0, 2.0))[0]);
  out.writeln("same in L/mol/s =", 1000.0 * flat(rt::eyring_rate(dg, t, 1.0, 2.0))[0], " m = 1 value =", flat(rt::eyring_rate(dg, t))[0]);
  out.writeln("m = 2, c0 = 1 mol/m^3 =", flat(rt::eyring_rate(dg, t, 1.0, 2.0, 1.0))[0]);
}
```

Output

```text
m = 2, c0 = 1000 mol/m^3 (m^3/mol/s) = 1.91301e-01
same in L/mol/s = 1.91301e+02  m = 1 value = 1.91301e+02
m = 2, c0 = 1 mol/m^3 = 1.91301e+02
```
<!-- /example -->

### Example 4

A transmission coefficient as a `Series`: the rate is multiplied by it. With the Wigner correction for an imaginary wavenumber of 1000 cm⁻¹ the rate at 200 K is increased by a factor of 3.

<!-- example: natsci/reference/rate_theory/eyring_rate_4.cpp -->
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
  const auto t = pluss::series::make({200.0, 300.0, 500.0});
  const auto dg = pluss::series::full({3}, 60000.0, f64);
  const auto kappa = rt::wigner(pluss::series::full({3}, 1000.0, f64), t);
  out.writeln("kappa =", flat(kappa), " k without =", flat(rt::eyring_rate(dg, t)), " k with =", flat(rt::eyring_rate(dg, t, kappa)));
}
```

Output

```text
kappa = [3.1563e+00, 1.9584e+00, 1.3450e+00]  k without = [8.9078e-04, 2.2347e+02, 5.6203e+06]  k with = [2.8116e-03, 4.3764e+02, 7.5594e+06]
```
<!-- /example -->

## See Also

- [`rt::tst_rate`](tst_rate.md) from partition functions.
- [`rt::eyring_fit`](eyring_fit.md) finds {math}`\Delta H^\ddagger` and {math}`\Delta S^\ddagger` from measured rate constants.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="vibrational.html">
    <span class="label">Previous</span>
    <span class="title">vibrational</span>
  </a>
  <a class="next-link" href="tst_rate.html">
    <span class="label">Next</span>
    <span class="title">tst_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
