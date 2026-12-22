# `delay::hutchinson_critical_delay`

[Back to Delay models](../delay.md)

The delay at which the delayed logistic equilibrium loses stability.

## Signature

```cpp
double delay::hutchinson_critical_delay(double r);
```

## What It Does

For the delayed logistic equation the equilibrium `N = K` is stable while `r tau < pi / 2` and unstable beyond it. At `r tau = pi / 2` a Hopf bifurcation occurs: the linearised equation has the purely imaginary root `i r`, so small oscillations of period `4 tau` appear. This function returns the threshold `tau* = pi / (2 r)`. Call it to place a delay below or above the threshold before integrating, or to check a computed stability boundary.

## Parameters

`r`
: Intrinsic growth rate, positive. The threshold falls as `r` rises.

## Returns

The critical delay `pi / (2 r)` as a `double`.

## Errors

None. A zero `r` returns infinity and a negative `r` a negative number, as the formula does.

## Practical Examples

### Example 1

The threshold for three growth rates.

<!-- example: natsci/reference/delay/hutchinson_critical_delay_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // tau* = pi / (2 r): the delay at which the equilibrium K of the delayed logistic loses stability.
  for (double r : {0.5, 1.0, 2.0})
    std::cout << "r = " << r << "  critical delay = " << delay::hutchinson_critical_delay(r) << "\n";
}
```

Output

```text
r = 0.500000  critical delay = 3.141593
r = 1.000000  critical delay = 1.570796
r = 2.000000  critical delay = 0.785398
```
<!-- /example -->

### Example 2

The threshold checked against the exact characteristic root: purely imaginary with period `4 tau*`.

<!-- example: natsci/reference/delay/hutchinson_critical_delay_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // At the critical delay the linearised equation x' = -r x(t - tau) has the purely imaginary root i r (period 4 tau); rightmost_root finds it.
  const double r = 1.5;
  const double tau = delay::hutchinson_critical_delay(r);
  const auto root = delay::rightmost_root(pluss::make_series({0.0}), pluss::make_series({r}), pluss::make_series({tau}));
  std::cout << "tau* = " << tau << "\n";
  std::cout << "real part = " << std::abs(root.re.items<double>()[0]) << "  imaginary part = " << root.im.items<double>()[0] << "  (r = " << r << ")\n";
  std::cout << "period = " << 2.0 * 3.14159265358979323846 / root.im.items<double>()[0] << "  4 tau* = " << 4.0 * tau << "\n";
}
```

Output

```text
tau* = 1.047198
real part = 0.000000  imaginary part = 1.500000  (r = 1.500000)
period = 4.188790  4 tau* = 4.188790
```
<!-- /example -->

### Example 3

Integration just below and just above the threshold: the late-time range of the density shrinks onto `K` in one case and stays a large oscillation in the other.

<!-- example: natsci/reference/delay/hutchinson_critical_delay_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(4);
  // Integrate N' = r N (1 - N(t - tau) / K) just below and just above the critical delay and compare the last swing around K.
  const double r = 1.0, k = 10.0;
  const double critical = delay::hutchinson_critical_delay(r);
  for (double factor : {0.8, 1.25}) {
    const double tau = factor * critical;
    const auto rate = [&](const pluss::Series &x, const pluss::Series &xd) { return delay::hutchinson_rate(x, xd, r, k); };
    const auto history = [&](double) { return pluss::make_series({8.0}); };
    const auto path = delay::integrate(rate, history, tau, 60.0, 100);
    double lo = 1e9, hi = -1e9;
    for (std::size_t i = path.states.size() * 4 / 5; i < path.states.size(); ++i) {
      const double v = path.states[i].items<double>()[0];
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    }
    std::cout << "tau = " << factor << " tau*  late range of N: [" << lo << ", " << hi << "]\n";
  }
}
```

Output

```text
tau = 0.8000 tau*  late range of N: [9.9953, 10.0034]
tau = 1.2500 tau*  late range of N: [0.8392, 27.9363]
```
<!-- /example -->

## See Also

- [`delay::rightmost_root`](rightmost_root.md) finds the root whose real part changes sign at this delay.
- [`delay::hutchinson_rate`](hutchinson_rate.md) is the equation this threshold belongs to.
- [`delay::integrate`](integrate.md) shows the oscillations.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nicholson_rate.html">
    <span class="label">Previous</span>
    <span class="title">nicholson_rate</span>
  </a>
  <a class="next-link" href="nicholson_equilibrium.html">
    <span class="label">Next</span>
    <span class="title">nicholson_equilibrium</span>
  </a>
</div>
<!-- apiref:nav:end -->
