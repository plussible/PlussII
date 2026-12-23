# `rt::wigner`

[Back to Rate theory](../rate_theory.md)

The Wigner tunnelling correction to a rate constant.

## Signature

```cpp
pluss::Series rt::wigner(
    const pluss::Series& imaginary_wavenumber_cm,
    const pluss::Series& temperature);
```

## What It Does

The factor {math}`\kappa = 1 + (hc\nu^\ddagger/k_BT)^2/24` by which tunnelling through the top of the barrier raises a transition-state rate, from the magnitude {math}`\nu^\ddagger` of the imaginary frequency of the transition state in cm⁻¹. It is the first term of an expansion in {math}`hc\nu^\ddagger/k_BT` and is right only when that ratio is below about 1 (high temperature, flat barrier); for deep tunnelling use [`rt::eckart`](eckart.md).

## Parameters

`imaginary_wavenumber_cm`
: The magnitude of the imaginary wavenumber of the transition state, in cm⁻¹, a `Series`.

`temperature`
: The temperatures in K, a `Series` that broadcasts with it.

## Returns

The factor, at least 1, as a `Series` of the broadcast shape. Give it to `kappa` of [`rt::eyring_rate`](eyring_rate.md) or [`rt::tst_rate`](tst_rate.md).

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

An imaginary wavenumber of 1000 cm⁻¹ at several temperatures: the correction falls from 3.2 at 200 K to 1.02 at 2000 K.

<!-- example: natsci/reference/rate_theory/wigner_1.cpp -->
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
  const auto t = pluss::series::make({200.0, 300.0, 500.0, 1000.0, 2000.0});
  out.writeln("kappa =", flat(rt::wigner(pluss::series::full({5}, 1000.0, f64), t)));
}
```

Output

```text
kappa = [3.1563, 1.9584, 1.3450, 1.0863, 1.0216]
```
<!-- /example -->

### Example 2

The formula, from the ratio {math}`x = hc\nu/k_BT`, for 1000 cm⁻¹ at 300 K.

<!-- example: natsci/reference/rate_theory/wigner_2.cpp -->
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
  const double x = hc * 1000.0 / (kb * 300.0);
  out.writeln("x =", x, " 1 + x^2 / 24 =", 1.0 + x * x / 24.0, " wigner =", flat(rt::wigner(pluss::series::make({1000.0}), pluss::series::make({300.0})))[0]);
}
```

Output

```text
x = 4.79592  1 + x^2 / 24 = 1.95837  wigner = 1.95837
```
<!-- /example -->

### Example 3

Against the Eckart integral for a symmetric 40 kJ/mol barrier: the two differ by 1% at 1500 K, where {math}`x < 1`, and by 60% at 300 K, where the Wigner expansion fails.

<!-- example: natsci/reference/rate_theory/wigner_3.cpp -->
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
  const auto t = pluss::series::make({300.0, 600.0, 1500.0});
  const auto n = pluss::series::full({3}, 1000.0, f64);
  out.writeln("wigner =", flat(rt::wigner(n, t)));
  out.writeln("eckart =", flat(rt::eckart(pluss::series::full({3}, 40000.0, f64), pluss::series::full({3}, 40000.0, f64), n, t)));
}
```

Output

```text
wigner = [1.9584, 1.2396, 1.0383]
eckart = [3.0049, 1.3072, 1.0509]
```
<!-- /example -->

## See Also

- [`rt::eckart`](eckart.md) integrates the transmission through a model barrier.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tst_rate.html">
    <span class="label">Previous</span>
    <span class="title">tst_rate</span>
  </a>
  <a class="next-link" href="eckart_transmission.html">
    <span class="label">Next</span>
    <span class="title">eckart_transmission</span>
  </a>
</div>
<!-- apiref:nav:end -->
