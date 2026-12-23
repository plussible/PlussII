# `rt::high_pressure_limit`

[Back to Rate theory](../rate_theory.md)

The thermal rate constant at high pressure from microcanonical rates.

## Signature

```cpp
pluss::Series rt::high_pressure_limit(
    const rt::Rrkm& r);
```

## What It Does

The thermal rate constant at pressures so high that collisions keep the molecules in a Boltzmann distribution, {math}`k_\infty = \sum_Ef(E)k(E)`, the population-weighted mean of the microcanonical rates of [`rt::rrkm`](rrkm.md). It agrees with transition-state theory, {math}`(k_BT/h)(Q^\ddagger/Q)e^{-E_0/k_BT}`, times the factor {math}`(\varepsilon/k_BT)/(1-e^{-\varepsilon/k_BT})` of the grid spacing {math}`\varepsilon` = 1 cm⁻¹, which is 1.001 at 600 K.

## Parameters

`r`
: The `rt::Rrkm` from [`rt::rrkm`](rrkm.md), for any number of temperatures.

## Returns

The rate constant in s⁻¹, a `Series` of the shape of the temperatures.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

Against transition-state theory for the ten-oscillator model (153, 197, 241, 289, 337, 401, 463, 557, 659 and 773 cm⁻¹, the 659 cm⁻¹ mode lost in the transition state) with a threshold of 4000 cm⁻¹ at 600 K: the ratio to {math}`(k_BT/h)(Q^\ddagger/Q)e^{-E_0/k_BT}` is the grid factor, and with it the two agree.

<!-- example: natsci/reference/rate_theory/high_pressure_limit_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const double t = 600.0, x = hc / (kb * t);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({t}));
  const double kinf = flat(rt::high_pressure_limit(r))[0];
  const double qr = rt::vibrational(pluss::series::make({153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}), pluss::series::zeros({}, f64).add(t)).item<double>();
  const double qt = rt::vibrational(pluss::series::make({153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}), pluss::series::zeros({}, f64).add(t)).item<double>();
  const double tst = kb * t / planck * qt / qr * std::exp(-4000.0 * x);
  out.writeln("k_inf =", kinf, " TST =", tst, " ratio =", kinf / tst, " grid factor =", x / (1.0 - std::exp(-x)));
}
```

Output

```text
k_inf = 6.786978e+08  TST = 6.778847e+08  ratio = 1.001199e+00  grid factor = 1.001199e+00
```
<!-- /example -->

### Example 2

Three thresholds, 3500, 4000 and 4500 cm⁻¹: each 500 cm⁻¹ multiplies the rate by {math}`e^{-500hc/k_BT}` = 0.30 at 600 K.

<!-- example: natsci/reference/rate_theory/high_pressure_limit_2.cpp -->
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
  const auto t = pluss::series::make({600.0});
  const double a = flat(rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 3500, t)))[0];
  const double b = flat(rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 4000, t)))[0];
  const double c = flat(rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 4500, t)))[0];
  out.writeln("k_inf =", a, b, c, " ratios =", b / a, c / b, " expected =", std::exp(-500.0 * hc / (kb * 600.0)));
}
```

Output

```text
k_inf = 2.25106e+09 6.78698e+08 2.04628e+08  ratios = 3.01501e-01 3.01501e-01  expected = 3.01501e-01
```
<!-- /example -->

### Example 3

Several temperatures at once: the rate rises by orders of magnitude from 400 to 1000 K, and the ratio to transition-state theory is the same grid factor at each.

<!-- example: natsci/reference/rate_theory/high_pressure_limit_3.cpp -->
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
  const auto t = pluss::series::make({400.0, 600.0, 800.0, 1000.0});
  const auto k = rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 4000, t));
  const auto qr = rt::vibrational(pluss::series::make({{153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}}), t);
  const auto qt = rt::vibrational(pluss::series::make({{153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}}), t);
  const auto tst = qt.div(qr).mul(t.mul(-1.0).reciprocal().mul(4000.0 * hc / kb).exp()).mul(t.mul(kb / planck));
  out.writeln("k_inf =", flat(k));
  out.writeln("k_inf / TST =", flat(k.div(tst)), " grid factors =", flat(t.reciprocal().mul(hc / kb).div(t.reciprocal().mul(-hc / kb).exp().neg().add(1.0))));
}
```

Output

```text
k_inf = [4.2710e+06, 6.7870e+08, 8.7016e+09, 4.0445e+10]
k_inf / TST = [1.0018e+00, 1.0012e+00, 1.0009e+00, 1.0007e+00]  grid factors = [1.0018e+00, 1.0012e+00, 1.0009e+00, 1.0007e+00]
```
<!-- /example -->

## See Also

- [`rt::strong_collision`](strong_collision.md) lowers it with the pressure.
- [`rt::tst_rate`](tst_rate.md) is the closed form.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rrkm.html">
    <span class="label">Previous</span>
    <span class="title">rrkm</span>
  </a>
  <a class="next-link" href="strong_collision.html">
    <span class="label">Next</span>
    <span class="title">strong_collision</span>
  </a>
</div>
<!-- apiref:nav:end -->
