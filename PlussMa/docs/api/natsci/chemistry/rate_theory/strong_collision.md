# `rt::strong_collision`

[Back to Rate theory](../rate_theory.md)

The unimolecular rate constant at any pressure with the strong-collision assumption.

## Signature

```cpp
pluss::Series rt::strong_collision(
    const rt::Rrkm& r,
    const pluss::Series& omega);
```

## What It Does

The thermal rate constant {math}`k_{uni}(\omega) = \sum_Ef(E)k(E)\,\omega/(\omega + k(E))` of the Lindemann-Hinshelwood scheme with RRKM microcanonical rates, in which every collision, at the frequency {math}`\omega`, replaces the molecule by one from the thermal distribution. At high collision frequency (high pressure) it tends to {math}`k_\infty` of [`rt::high_pressure_limit`](high_pressure_limit.md); at low frequency it is {math}`\omega` times the fraction of molecules above the threshold, since each activated molecule reacts before the next collision. Real collisions transfer only a part of the energy, so the true rate lies below this one; [`rt::weak_collision`](weak_collision.md) accounts for that.

## Parameters

`r`
: The `rt::Rrkm` from [`rt::rrkm`](rrkm.md).

`omega`
: The collision frequencies in s⁻¹ (proportional to the pressure), a `Series` of any shape.

## Returns

The rate constant in s⁻¹, a `Series` with the shape of `omega` (and of the temperatures when `r` holds several).

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

The fall-off at 600 K: {math}`k_{uni}/k_\infty` over sixteen decades of the collision frequency rises from 0 to 1.

<!-- example: natsci/reference/rate_theory/strong_collision_1.cpp -->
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

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto omega = pluss::series::arange(0, 17, 1, f64).sub(2.0).mul(std::log(10.0)).exp();
  const auto k = rt::strong_collision(r, omega);
  out.writeln("log10 omega =", flat(pluss::series::arange(0, 17, 1, f64).sub(2.0)));
  out.writeln("k_uni / k_inf =", flat(k.div(rt::high_pressure_limit(r))));
}
```

Output

```text
log10 omega = [-2.0000e+00, -1.0000e+00, 0.0000e+00, 1.0000e+00, 2.0000e+00, 3.0000e+00, 4.0000e+00, 5.0000e+00, 6.0000e+00, 7.0000e+00, 8.0000e+00, 9.0000e+00, 1.0000e+01, 1.1000e+01, 1.2000e+01, 1.3000e+01, 1.4000e+01]
k_uni / k_inf = [1.8458e-12, 1.8458e-11, 1.8458e-10, 1.8458e-09, 1.8458e-08, 1.8458e-07, 1.8457e-06, 1.8447e-05, 1.8348e-04, 1.7510e-03, 1.3889e-02, 8.1473e-02, 3.1869e-01, 7.1459e-01, 9.4680e-01, 9.9395e-01, 9.9939e-01]
```
<!-- /example -->

### Example 2

The low-pressure limit: {math}`k_{uni}/\omega` tends to the fraction of the population above the threshold.

<!-- example: natsci/reference/rate_theory/strong_collision_2.cpp -->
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

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto k = rt::strong_collision(r, pluss::series::make({1e-2, 1.0}));
  out.writeln("k_uni / omega =", flat(k.div(pluss::series::make({1e-2, 1.0}))), " fraction above the threshold =", flat(r.population.slice(1, 4000, 24000, 1).sum())[0]);
}
```

Output

```text
k_uni / omega = [1.2527e-01, 1.2527e-01]  fraction above the threshold = 1.2527e-01
```
<!-- /example -->

### Example 3

The collision frequency at which the rate has fallen to half of its limit (the centre of the fall-off) rises with the temperature, because the molecules that react have more energy and react faster: the collision frequency at which the rate has fallen to half is read from a grid of {math}`\log_{10}\omega` in steps of 0.25 from 0 to 15.75, for 500, 700 and 900 K.

<!-- example: natsci/reference/rate_theory/strong_collision_3.cpp -->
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

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto omega = pluss::series::arange(0, 64, 1, f64).mul(0.25).mul(std::log(10.0)).exp();
  for (const double t : {500.0, 700.0, 900.0}) {
    const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({t}));
    const auto k = rt::strong_collision(r, omega);
    const double below = flat(k.lt(rt::high_pressure_limit(r).mul(0.5)).to(f64).sum())[0];
    out.writeln("T =", t, " half value at log10 omega =", 0.25 * below);
  }
}
```

Output

```text
T = 500.000  half value at log10 omega = 10.250
T = 700.000  half value at log10 omega = 10.750
T = 900.000  half value at log10 omega = 11.250
```
<!-- /example -->

## See Also

- [`rt::weak_collision`](weak_collision.md) for incomplete energy transfer.
- [`rt::high_pressure_limit`](high_pressure_limit.md) is the limit.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="high_pressure_limit.html">
    <span class="label">Previous</span>
    <span class="title">high_pressure_limit</span>
  </a>
  <a class="next-link" href="hindered_rotor_levels.html">
    <span class="label">Next</span>
    <span class="title">hindered_rotor_levels</span>
  </a>
</div>
<!-- apiref:nav:end -->
