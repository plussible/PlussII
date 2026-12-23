# `rt::eckart`

[Back to Rate theory](../rate_theory.md)

The tunnelling correction of an Eckart barrier at a given temperature.

## Signature

```cpp
pluss::Series rt::eckart(
    const pluss::Series& v1,
    const pluss::Series& v2,
    const pluss::Series& imaginary_wavenumber_cm,
    const pluss::Series& temperature,
    int points = 801,
    double u_max = 80.0);
```

## What It Does

The correction {math}`\kappa(T) = e^{V_1/RT}\int T(E)e^{-E/RT}dE/RT`: the ratio of the thermally averaged quantum transmission through an Eckart barrier ([`rt::eckart_transmission`](eckart_transmission.md)) to the classical passage over the top, which is the transmission coefficient to give to `kappa` of [`rt::eyring_rate`](eyring_rate.md). It is above 1 where tunnelling matters (low temperature, thin barrier) and tends to 1 at high temperature. The energy integral is done in the variable {math}`s = \sqrt{(E - E_0)/RT}`, where the integrand is smooth, by Simpson's rule on `points` nodes up to the energy `u_max` times {math}`RT` above the threshold.

## Parameters

`v1`
: The barrier height above the reactants in J/mol, a `Series`.

`v2`
: The barrier height above the products in J/mol, a `Series` of the same shape.

`imaginary_wavenumber_cm`
: The magnitude of the imaginary wavenumber at the top in cm⁻¹, a `Series` of the same shape.

`temperature`
: The temperatures in K, a `Series` of the same shape.

`points`
: The number of nodes of the Simpson integration (an even number is raised by one); 801 is converged for most barriers.

`u_max`
: The upper limit of the energy, in units of {math}`RT` above the threshold; 80 makes the neglected tail negligible.

## Returns

The correction as a `Series` of the shape of the inputs.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

A symmetric barrier of 40 kJ/mol with an imaginary wavenumber of 1000 cm⁻¹: tunnelling raises the rate by a factor of 19 at 200 K, 3.0 at 300 K and by 11% at 1000 K.

<!-- example: natsci/reference/rate_theory/eckart_1.cpp -->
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
  const auto t = pluss::series::make({200.0, 300.0, 500.0, 1000.0});
  const auto v = pluss::series::full({4}, 40000.0, f64);
  out.writeln("kappa =", flat(rt::eckart(v, v, pluss::series::full({4}, 1000.0, f64), t)));
}
```

Output

```text
kappa = [18.8311, 3.0049, 1.4653, 1.1083]
```
<!-- /example -->

### Example 2

Convergence in the number of nodes: 101 nodes already agree to five digits, and 401 and 3201 nodes to eight.

<!-- example: natsci/reference/rate_theory/eckart_2.cpp -->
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
  const auto t = pluss::series::make({300.0});
  const auto v = pluss::series::make({40000.0});
  const auto nu = pluss::series::make({1000.0});
  for (const int points : {101, 401, 3201})
    out.writeln("points", points, " kappa =", flat(rt::eckart(v, v, nu, t, points))[0]);
}
```

Output

```text
points 101  kappa = 3.00487240
points 401  kappa = 3.00490149
points 3201  kappa = 3.00490149
```
<!-- /example -->

### Example 3

The upper limit of the integral: 40, 80 and 160 times {math}`RT` agree, so the tail beyond is negligible.

<!-- example: natsci/reference/rate_theory/eckart_3.cpp -->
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
  const auto t = pluss::series::make({300.0});
  const auto v = pluss::series::make({40000.0});
  const auto nu = pluss::series::make({1000.0});
  for (const double u_max : {40.0, 80.0, 160.0})
    out.writeln("u_max", u_max, " kappa =", flat(rt::eckart(v, v, nu, t, 801, u_max))[0]);
}
```

Output

```text
u_max 40.00000000  kappa = 3.00490149
u_max 80.00000000  kappa = 3.00490149
u_max 160.00000000  kappa = 3.00490149
```
<!-- /example -->

### Example 4

An exothermic reaction (40 kJ/mol from the reactants, 140 from the products) tunnels slightly more than the symmetric barrier of the same height ({math}`3.016` against {math}`3.005` at 300 K), because its barrier is narrower on the product side.

<!-- example: natsci/reference/rate_theory/eckart_4.cpp -->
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
  const auto t = pluss::series::full({2}, 300.0, f64);
  const auto v1 = pluss::series::full({2}, 40000.0, f64);
  const auto v2 = pluss::series::make({40000.0, 140000.0});
  out.writeln("kappa (symmetric, exothermic) =", flat(rt::eckart(v1, v2, pluss::series::full({2}, 1000.0, f64), t)));
}
```

Output

```text
kappa (symmetric, exothermic) = [3.0049, 3.0164]
```
<!-- /example -->

## See Also

- [`rt::wigner`](wigner.md) is the simple form.
- [`rt::eyring_rate`](eyring_rate.md) takes the result as `kappa`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eckart_transmission.html">
    <span class="label">Previous</span>
    <span class="title">eckart_transmission</span>
  </a>
  <a class="next-link" href="eyring_fit.html">
    <span class="label">Next</span>
    <span class="title">eyring_fit</span>
  </a>
</div>
<!-- apiref:nav:end -->
