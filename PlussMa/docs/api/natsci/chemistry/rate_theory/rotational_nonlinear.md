# `rt::rotational_nonlinear`

[Back to Rate theory](../rate_theory.md)

The rotational partition function of a non-linear molecule.

## Signature

```cpp
pluss::Series rt::rotational_nonlinear(
    const dynamics::Coeff& a_cm,
    const dynamics::Coeff& b_cm,
    const dynamics::Coeff& c_cm,
    const dynamics::Coeff& symmetry,
    const pluss::Series& temperature);
```

## What It Does

The high-temperature rotational partition function of a non-linear molecule, {math}`q_{rot} = (\sqrt\pi/\sigma)(k_BT/hc)^{3/2}/\sqrt{ABC}`, from the three rotational constants {math}`A, B, C` in cm⁻¹ and the symmetry number {math}`\sigma` (2 for water, 3 for ammonia, 12 for methane). It grows as {math}`T^{3/2}`, and is valid when {math}`k_BT` is large against all three {math}`hc` constants.

## Parameters

`a_cm`
: The rotational constant {math}`A` in cm⁻¹: a number, or a `Series` that gives one value per lane.

`b_cm`
: The rotational constant {math}`B` in cm⁻¹: a number, or a `Series` that gives one value per lane.

`c_cm`
: The rotational constant {math}`C` in cm⁻¹: a number, or a `Series` that gives one value per lane.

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

Water ({math}`A = 27.88, B = 14.51, C = 9.28` cm⁻¹, {math}`\sigma = 2`) at 298.15 K.

<!-- example: natsci/reference/rate_theory/rotational_nonlinear_1.cpp -->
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
  const double q = flat(rt::rotational_nonlinear(27.88, 14.51, 9.28, 2.0, t))[0];
  out.writeln("q =", q, " explicit =", std::sqrt(std::numbers::pi) / 2.0 * std::pow(kb * 298.15 / hc, 1.5) / std::sqrt(27.88 * 14.51 * 9.28));
}
```

Output

```text
q = 43.1472  explicit = 43.1472
```
<!-- /example -->

### Example 2

A spherical top (methane, {math}`A = B = C = 5.2412` cm⁻¹, {math}`\sigma = 12`) against the sum {math}`\sigma^{-1}\sum_J(2J+1)^2e^{-BJ(J+1)hc/k_BT}`: the closed form is 0.6% low at 298.15 K.

<!-- example: natsci/reference/rate_theory/rotational_nonlinear_2.cpp -->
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
  const double x = hc * 5.2412 / (kb * 298.15);
  const double exact = j.mul(2.0).add(1.0).square().mul(j.mul(j.add(1.0)).mul(-x).exp()).sum().item<double>() / 12.0;
  const double q = flat(rt::rotational_nonlinear(5.2412, 5.2412, 5.2412, 12.0, t))[0];
  out.writeln("closed form =", q, " exact sum =", exact, " ratio =", q / exact);
}
```

Output

```text
closed form = 36.7206  exact sum = 36.9535  ratio = 0.9937
```
<!-- /example -->

### Example 3

Several temperatures: the partition function is proportional to {math}`T^{3/2}`, and doubling the symmetry number halves it.

<!-- example: natsci/reference/rate_theory/rotational_nonlinear_3.cpp -->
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
  const auto t = pluss::series::make({150.0, 300.0, 600.0});
  const auto q = rt::rotational_nonlinear(27.88, 14.51, 9.28, 2.0, t);
  out.writeln("q =", flat(q), " ratios =", flat(q.slice(0, 1, 3, 1).div(q.slice(0, 0, 2, 1))), " (2^1.5 = 2.828)");
  out.writeln("with sigma = 4 =", flat(rt::rotational_nonlinear(27.88, 14.51, 9.28, 4.0, t)));
}
```

Output

```text
q = [15.397, 43.549, 123.176]  ratios = [2.828, 2.828]  (2^1.5 = 2.828)
with sigma = 4 = [7.699, 21.775, 61.588]
```
<!-- /example -->

## See Also

- [`rt::rotational_linear`](rotational_linear.md) for a linear molecule.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rotational_linear.html">
    <span class="label">Previous</span>
    <span class="title">rotational_linear</span>
  </a>
  <a class="next-link" href="vibrational.html">
    <span class="label">Next</span>
    <span class="title">vibrational</span>
  </a>
</div>
<!-- apiref:nav:end -->
