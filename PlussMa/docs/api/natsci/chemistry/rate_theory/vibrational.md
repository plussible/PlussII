# `rt::vibrational`

[Back to Rate theory](../rate_theory.md)

The vibrational partition function of a molecule.

## Signature

```cpp
pluss::Series rt::vibrational(
    const pluss::Series& wavenumbers,
    const pluss::Series& temperature);
```

## What It Does

The vibrational partition function {math}`q_{vib} = \prod_j 1/(1 - e^{-hc\nu_j/k_BT})`, with the energy zero at the lowest vibrational level, for harmonic modes of wavenumbers {math}`\nu_j` in cm⁻¹. Each mode contributes about 1 when {math}`hc\nu \gg k_BT` (the mode is frozen) and {math}`k_BT/hc\nu` when {math}`hc\nu \ll k_BT`. The zero-point energies belong in the barrier height of [`rt::tst_rate`](tst_rate.md), not here.

## Parameters

`wavenumbers`
: The vibrational wavenumbers in cm⁻¹, a `Series` whose last axis lists the modes; leading axes are molecules.

`temperature`
: The temperatures in K, a `Series` of the shape of `wavenumbers` without its last axis.

## Returns

The dimensionless partition function, a `Series` of the shape of `temperature`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

Water ({math}`3657, 1595, 3756` cm⁻¹) at 298.15 K: all modes are far above {math}`k_BT` (207 cm⁻¹) and the function is close to 1; at 1500 K it has grown.

<!-- example: natsci/reference/rate_theory/vibrational_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto nu = pluss::series::make({{3657.0, 1595.0, 3756.0}, {3657.0, 1595.0, 3756.0}});
  out.writeln("q_vib =", flat(rt::vibrational(nu, pluss::series::make({298.15, 1500.0}))));
}
```

Output

```text
q_vib = [1.000454, 1.352708]
```
<!-- /example -->

### Example 2

Against the sum over levels {math}`\sum_ne^{-nhc\nu/k_BT}` for a mode of 500 cm⁻¹ at 600 K: the closed form is the sum of the geometric series.

<!-- example: natsci/reference/rate_theory/vibrational_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const double x = hc * 500.0 / (kb * 600.0);
  const auto n = pluss::series::arange(0, 200, 1, f64);
  const auto q = rt::vibrational(pluss::series::make({500.0}), pluss::series::zeros({}, f64).add(600.0));
  out.writeln("sum over levels =", n.mul(-x).exp().sum().item<double>(), " rt::vibrational =", q.item<double>());
}
```

Output

```text
sum over levels = 1.43164203  rt::vibrational = 1.43164203
```
<!-- /example -->

### Example 3

The classical limit: at 5000 K a mode of 200 cm⁻¹ has {math}`q \to k_BT/hc\nu` (plus one half).

<!-- example: natsci/reference/rate_theory/vibrational_3.cpp -->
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
  const auto q = rt::vibrational(pluss::series::make({200.0}), pluss::series::zeros({}, f64).add(5000.0));
  out.writeln("q =", q.item<double>(), " kT / hc nu =", kb * 5000.0 / (hc * 200.0), " kT / hc nu + 1/2 =", kb * 5000.0 / (hc * 200.0) + 0.5);
}
```

Output

```text
q = 17.8807  kT / hc nu = 17.3759  kT / hc nu + 1/2 = 17.8759
```
<!-- /example -->

## See Also

- [`rt::beyer_swinehart`](beyer_swinehart.md) counts the vibrational states one by one.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rotational_nonlinear.html">
    <span class="label">Previous</span>
    <span class="title">rotational_nonlinear</span>
  </a>
  <a class="next-link" href="eyring_rate.html">
    <span class="label">Next</span>
    <span class="title">eyring_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
