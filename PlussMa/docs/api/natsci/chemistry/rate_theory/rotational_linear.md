# `rt::rotational_linear`

[Back to Rate theory](../rate_theory.md)

The rotational partition function of a linear molecule.

## Signature

```cpp
pluss::Series rt::rotational_linear(
    const dynamics::Coeff& rotational_constant_cm,
    const dynamics::Coeff& symmetry,
    const pluss::Series& temperature);
```

## What It Does

The high-temperature rotational partition function of a linear molecule, {math}`q_{rot} = k_BT/(\sigma hcB)`, with the rotational constant {math}`B` in cm⁻¹ and the symmetry number {math}`\sigma` (1 for a molecule like CO, 2 for a symmetric one like N₂ or CO₂). It is the integral of the rotational sum and is accurate when {math}`k_BT` is much larger than {math}`hcB`, within about {math}`1/3` of the exact sum.

## Parameters

`rotational_constant_cm`
: The rotational constant {math}`B` in cm⁻¹: a number, or a `Series` that gives one value per lane.

`symmetry`
: The rotational symmetry number: a number, or a `Series` that gives one value per lane.

`temperature`
: The temperatures in K, a `Series`.

## Returns

The dimensionless partition function, a `Series` of the broadcast shape.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

Carbon monoxide ({math}`B = 1.9313` cm⁻¹, {math}`\sigma = 1`) and nitrogen ({math}`B = 1.998` cm⁻¹, {math}`\sigma = 2`) at 298.15 K: the second has half the partition function of a molecule with the same constant and no symmetry.

<!-- example: natsci/reference/rate_theory/rotational_linear_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto t = pluss::series::make({298.15});
  out.writeln("CO =", flat(rt::rotational_linear(1.9313, 1.0, t))[0], " N2 =", flat(rt::rotational_linear(1.998, 2.0, t))[0]);
  out.writeln("kT / (hc B) for CO =", kb * 298.15 / (hc * 1.9313));
}
```

Output

```text
CO = 107.298  N2 = 51.858
kT / (hc B) for CO = 107.298
```
<!-- /example -->

### Example 2

Against the exact sum {math}`\sum_J(2J+1)e^{-BJ(J+1)hc/k_BT}` for CO: the closed form is low by about 1/3, the first correction of the Euler-Maclaurin expansion.

<!-- example: natsci/reference/rate_theory/rotational_linear_2.cpp -->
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
  const auto t = pluss::series::make({298.15});
  const auto j = pluss::series::arange(0, 400, 1, f64);
  const double x = hc * 1.9313 / (kb * 298.15);
  const auto exact = j.mul(2.0).add(1.0).mul(j.mul(j.add(1.0)).mul(-x).exp()).sum();
  const double q = flat(rt::rotational_linear(1.9313, 1.0, t))[0];
  out.writeln("closed form =", q, " exact sum =", exact.item<double>(), " difference =", exact.item<double>() - q, " (1/3 expected)");
}
```

Output

```text
closed form = 107.2980  exact sum = 107.6320  difference = 0.3340  (1/3 expected)
```
<!-- /example -->

### Example 3

Several temperatures: the partition function is proportional to {math}`T`.

<!-- example: natsci/reference/rate_theory/rotational_linear_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto t = pluss::series::make({100.0, 200.0, 400.0, 800.0});
  out.writeln("q =", flat(rt::rotational_linear(1.9313, 1.0, t)));
}
```

Output

```text
q = [35.988, 71.976, 143.952, 287.903]
```
<!-- /example -->

### Example 4

Several molecules at 298.15 K, with `B` and `symmetry` as `Series`: CO, N₂ and CO₂ ({math}`B = 0.39022` cm⁻¹, {math}`\sigma = 2`).

<!-- example: natsci/reference/rate_theory/rotational_linear_4.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto b = pluss::series::make({1.9313, 1.998, 0.39022});
  const auto sigma = pluss::series::make({1.0, 2.0, 2.0});
  out.writeln("q =", flat(rt::rotational_linear(b, sigma, pluss::series::full({3}, 298.15, f64))));
}
```

Output

```text
q = [107.298, 51.858, 265.523]
```
<!-- /example -->

## See Also

- [`rt::rotational_nonlinear`](rotational_nonlinear.md) for a non-linear molecule.
- [`rt::translational_per_volume`](translational_per_volume.md) and [`rt::vibrational`](vibrational.md) are the other factors.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="translational_per_volume.html">
    <span class="label">Previous</span>
    <span class="title">translational_per_volume</span>
  </a>
  <a class="next-link" href="rotational_nonlinear.html">
    <span class="label">Next</span>
    <span class="title">rotational_nonlinear</span>
  </a>
</div>
<!-- apiref:nav:end -->
