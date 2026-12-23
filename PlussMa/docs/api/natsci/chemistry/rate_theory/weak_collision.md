# `rt::weak_collision`

[Back to Rate theory](../rate_theory.md)

The unimolecular rate constant with incomplete energy transfer at any pressure.

## Signature

```cpp
pluss::Series rt::weak_collision(
    const rt::MasterEquation& m,
    const pluss::Series& omega);
```

## What It Does

The thermal rate constant of a reaction in which each collision, at the frequency {math}`\omega`, moves the molecule only a part of the way to the thermal distribution: the negative of the largest eigenvalue of the generator {math}`\omega(C - I) - \mathrm{diag}(k)` of [`rt::master_equation`](master_equation.md), found by one symmetric eigenvalue computation for each frequency. The eigenvalue is computed to an absolute accuracy of about {math}`10^{-16}` times the largest rate constant of the grains (here some {math}`10^{13}` s⁻¹), so a rate constant below about {math}`10^{-3}` s⁻¹ is lost in rounding; that is, frequencies below about {math}`10^{2}` s⁻¹ in this model, far under any pressure of interest. At high frequency it tends to the high-pressure limit of [`rt::high_pressure_limit`](high_pressure_limit.md), whatever {math}`\alpha`; at low frequency it is proportional to {math}`\omega` but below the strong-collision value, because several collisions are needed to bring a molecule above the threshold; the fall-off starts at a higher pressure than in [`rt::strong_collision`](strong_collision.md).

## Parameters

`m`
: The `rt::MasterEquation` from [`rt::master_equation`](master_equation.md).

`omega`
: The collision frequencies in s⁻¹, a `Series` of any shape.

## Returns

The rate constant in s⁻¹, a `Series` of the shape of `omega`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

At a very high collision frequency the rate is the high-pressure limit, whatever the energy transfer: with {math}`\alpha = 100` cm⁻¹ the rate is 14% below it at {math}`10^{14}` s⁻¹, because the collisions have to outrun the fastest reacting grains, and 0.2% below it at {math}`10^{16}` s⁻¹.

<!-- example: natsci/reference/rate_theory/weak_collision_1.cpp -->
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

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto m = rt::master_equation(r, 300, 100.0);
  out.writeln("k_uni at omega = 1e12, 1e14, 1e16 =", flat(rt::weak_collision(m, pluss::series::make({1e12, 1e14, 1e16}))), " k_inf =", flat(rt::high_pressure_limit(r))[0]);
}
```

Output

```text
k_uni at omega = 1e12, 1e14, 1e16 = [1.20857e+08, 5.86054e+08, 6.77375e+08]  k_inf = 6.78698e+08
```
<!-- /example -->

### Example 2

The fall-off with {math}`\alpha = 100` cm⁻¹: the weak-collision rate is below the strong-collision one at every pressure, by a factor of 160 at {math}`10^3` s⁻¹, and the two approach each other only at the highest frequencies.

<!-- example: natsci/reference/rate_theory/weak_collision_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto m = rt::master_equation(r, 300, 100.0);
  const auto omega = pluss::series::make({1e3, 1e6, 1e9, 1e12, 1e15});
  out.writeln("weak   =", flat(rt::weak_collision(m, omega)));
  out.writeln("strong =", flat(rt::strong_collision(r, omega)));
}
```

Output

```text
weak   = [7.869e-01, 7.870e+02, 6.326e+05, 1.209e+08, 6.661e+08]
strong = [1.253e+02, 1.245e+05, 5.530e+07, 6.426e+08, 6.787e+08]
```
<!-- /example -->

### Example 3

The mean energy transferred per collision at {math}`\omega = 10^9` s⁻¹: the rate rises with {math}`\alpha` toward the strong-collision value.

<!-- example: natsci/reference/rate_theory/weak_collision_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto omega = pluss::series::make({1e9});
  for (const double alpha : {50.0, 200.0, 1000.0, 5000.0})
    out.writeln("alpha =", alpha, " k_uni =", flat(rt::weak_collision(rt::master_equation(r, 300, alpha), omega))[0]);
  out.writeln("strong collision =", flat(rt::strong_collision(r, omega))[0]);
}
```

Output

```text
alpha = 5.000e+01  k_uni = 3.533e+04
alpha = 2.000e+02  k_uni = 3.171e+06
alpha = 1.000e+03  k_uni = 2.950e+07
alpha = 5.000e+03  k_uni = 5.345e+07
strong collision = 5.530e+07
```
<!-- /example -->

### Example 4

The low-pressure limit: the rate is proportional to the frequency, so {math}`k_{uni}/\omega` is the same at {math}`10^3`, {math}`10^4` and {math}`10^5` s⁻¹ (to the digits shown).

<!-- example: natsci/reference/rate_theory/weak_collision_4.cpp -->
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

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto m = rt::master_equation(r, 300, 200.0);
  const auto omega = pluss::series::make({1e3, 1e4, 1e5});
  out.writeln("k_uni / omega =", flat(rt::weak_collision(m, omega).div(omega)));
}
```

Output

```text
k_uni / omega = [4.87525e-03, 4.87518e-03, 4.87420e-03]
```
<!-- /example -->

## See Also

- [`rt::strong_collision`](strong_collision.md) is the limit of complete transfer.
- [`rt::high_pressure_limit`](high_pressure_limit.md) is the high-pressure value.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="master_equation.html">
    <span class="label">Previous</span>
    <span class="title">master_equation</span>
  </a>
</div>
<!-- apiref:nav:end -->
