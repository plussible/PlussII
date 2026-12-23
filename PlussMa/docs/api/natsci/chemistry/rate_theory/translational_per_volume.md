# `rt::translational_per_volume`

[Back to Rate theory](../rate_theory.md)

The translational partition function of a gas molecule per unit volume.

## Signature

```cpp
pluss::Series rt::translational_per_volume(
    const dynamics::Coeff& mass_kg,
    const pluss::Series& temperature);
```

## What It Does

The translational partition function divided by the volume, {math}`q_{trans}/V = (2\pi mk_BT/h^2)^{3/2}`, in m⁻³. It is the number of translational states per unit volume that are thermally accessible, and it equals {math}`1/\Lambda^3` for the thermal de Broglie wavelength {math}`\Lambda = h/\sqrt{2\pi mk_BT}`. Multiply by the volume (or divide by the standard concentration times {math}`N_A`) to get the partition function of a mole of gas in a vessel; for a rate constant the ratio of two such functions of reactants and a transition state is taken, as in [`rt::tst_rate`](tst_rate.md).

## Parameters

`mass_kg`
: The mass of one molecule in kg: a number, or a `Series` that gives one value per lane.

`temperature`
: The temperatures in K, a `Series` of any shape.

## Returns

The partition function per volume in m⁻³, a `Series` of the broadcast shape.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

Argon at 300 K, mass {math}`6.63\times10^{-26}` kg: the partition function per volume and the thermal wavelength {math}`\Lambda = (q/V)^{-1/3}`, about 16 pm.

<!-- example: natsci/reference/rate_theory/translational_per_volume_1.cpp -->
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
  const double mass = 39.948 * 1.66053906660e-27;
  const auto q = rt::translational_per_volume(mass, pluss::series::make({300.0}));
  out.writeln("q / V (1/m^3) =", flat(q)[0], " thermal wavelength (pm) =", std::pow(flat(q)[0], -1.0 / 3.0) * 1e12);
  out.writeln("explicit =", std::pow(2.0 * std::numbers::pi * mass * kb * 300.0 / (planck * planck), 1.5));
}
```

Output

```text
q / V (1/m^3) = 2.46561e+32  thermal wavelength (pm) = 1.59475e+01
explicit = 2.46561e+32
```
<!-- /example -->

### Example 2

The partition function grows as {math}`T^{3/2}`: the ratio of the values at 4 times the temperature is 8.

<!-- example: natsci/reference/rate_theory/translational_per_volume_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto q = flat(rt::translational_per_volume(6.63e-26, pluss::series::make({100.0, 400.0})));
  out.writeln("ratio =", q[1] / q[0]);
}
```

Output

```text
ratio = 8.0000
```
<!-- /example -->

### Example 3

Several gases at 298.15 K, with `mass_kg` as a `Series`: the partition function is proportional to {math}`m^{3/2}`, so xenon (131.3 u) has {math}`(131.3/4.0)^{3/2}` = 188 times that of helium.

<!-- example: natsci/reference/rate_theory/translational_per_volume_3.cpp -->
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
  const auto mass = pluss::series::make({4.0026, 39.948, 131.293}).mul(1.66053906660e-27);
  const auto q = rt::translational_per_volume(mass, pluss::series::full({3}, 298.15, f64));
  out.writeln("q / V =", flat(q));
  out.writeln("relative to helium =", flat(q.div(q.select(0, 0))), " (m / m_He)^1.5 =", flat(mass.div(mass.select(0, 0)).pow(1.5)));
}
```

Output

```text
q / V = [7.7476e+30, 2.4428e+32, 1.4555e+33]
relative to helium = [1.0000e+00, 3.1530e+01, 1.8787e+02]  (m / m_He)^1.5 = [1.0000e+00, 3.1530e+01, 1.8787e+02]
```
<!-- /example -->

## See Also

- [`rt::rotational_linear`](rotational_linear.md), [`rt::rotational_nonlinear`](rotational_nonlinear.md) and [`rt::vibrational`](vibrational.md) are the other factors of a molecular partition function.
- [`rt::tst_rate`](tst_rate.md) uses the ratio of partition functions.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="rotational_linear.html">
    <span class="label">Next</span>
    <span class="title">rotational_linear</span>
  </a>
</div>
<!-- apiref:nav:end -->
