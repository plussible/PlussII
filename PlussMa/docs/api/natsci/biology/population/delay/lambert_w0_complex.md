# `delay::lambert_w0_complex`

[Back to Delay models](../delay.md)

The principal branch of the Lambert W function for complex arguments.

## Signature

```cpp
delay::Complex delay::lambert_w0_complex(
    const pluss::Series& z_re,
    const pluss::Series& z_im,
    int path_steps = 64,
    int newton_per_step = 5);
```

## What It Does

Solves `w e^w = z` for the principal branch `W0`, for real and imaginary parts held in two `Series` of the same shape. Real arguments from `-1/e` up give real values; real arguments below `-1/e` and all complex arguments give complex ones, with the sign convention that the imaginary part is non-negative on the upper side of the cut. The solution is found by following the argument from `0` to `z` along a short path and applying Newton steps at each point, then polishing at `z` itself until the residual is at rounding level (this keeps the value accurate even at the branch point `z = -1/e`, where Newton alone converges slowly). It is the tool behind the exact stability analysis in `delay::rightmost_root`.

## Parameters

`z_re`
: Real part of the argument, any shape.

`z_im`
: Imaginary part, same shape as `z_re`.

`path_steps`
: Number of points on the path from `0` to `z`. More steps are safer for arguments far from `0` or near the cut; the default of 64 suits all the arguments in this reference.

`newton_per_step`
: Newton steps applied at each point on the path. Raise it only if a case fails to converge.

## Returns

A `delay::Complex` with two `Series` fields, shaped like `z_re`:

| Field | Type | Meaning |
|---|---|---|
| `re` | `Series` | Real part of `W0(z)`. |
| `im` | `Series` | Imaginary part of `W0(z)`. |

## Errors

None are raised. Arguments with non-finite parts give non-finite results.

## Practical Examples

### Example 1

Real arguments: `W(0) = 0`, the omega constant `W(1)`, and `W(e) = 1`.

<!-- example: natsci/reference/delay/lambert_w0_complex_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(10);
  // W(z) solves w e^w = z. For real z >= 0 it is real: W(1) is the omega constant 0.5671432904.
  const auto w = delay::lambert_w0_complex(pluss::make_series({0.0, 1.0, std::exp(1.0)}), pluss::make_series({0.0, 0.0, 0.0}));
  const auto re = w.re.items<double>(), im = w.im.items<double>();
  for (std::size_t i = 0; i < re.size(); ++i)
    std::cout << "W = " << re[i] << " + " << std::abs(im[i]) << " i\n";
}
```

Output

```text
W = 0.0000000000 + 0.0000000000 i
W = 0.5671432904 + 0.0000000000 i
W = 1.0000000000 + 0.0000000000 i
```
<!-- /example -->

### Example 2

Complex and branch-point arguments, each result checked by substituting it back into `w e^w`.

<!-- example: natsci/reference/delay/lambert_w0_complex_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(10);
  // Complex and negative arguments: W(i), and W(-1/e) = -1 at the branch point. Each result is checked by substituting it back into w e^w.
  const double branch = -std::exp(-1.0);
  const auto zr = pluss::make_series({0.0, branch, -0.2});
  const auto zi = pluss::make_series({1.0, 0.0, 0.0});
  const auto w = delay::lambert_w0_complex(zr, zi);
  const auto re = w.re.items<double>(), im = w.im.items<double>();
  for (std::size_t i = 0; i < re.size(); ++i) {
    const std::complex<double> value(re[i], im[i]);
    const std::complex<double> back = value * std::exp(value);
    std::cout << "z = (" << zr.items<double>()[i] << ", " << zi.items<double>()[i] << ")  W = (" << re[i] << ", " << im[i] << ")  |w e^w - z| = "
              << std::abs(back - std::complex<double>(zr.items<double>()[i], zi.items<double>()[i])) << "\n";
  }
}
```

Output

```text
z = (0.0000000000, 1.0000000000)  W = (0.3746990207, 0.5764127230)  |w e^w - z| = 0.0000000000
z = (-0.3678794412, 0.0000000000)  W = (-0.9999999804, 0.0000000123)  |w e^w - z| = 0.0000000000
z = (-0.2000000000, 0.0000000000)  W = (-0.2591711018, 0.0000000000)  |w e^w - z| = 0.0000000000
```
<!-- /example -->

### Example 3

The path length: even one step reaches full accuracy for an easy argument, because the final polish does the work.

<!-- example: natsci/reference/delay/lambert_w0_complex_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(10);
  // The two optional knobs: path_steps walks from 0 to z in that many Newton continuation steps, newton_per_step refines each step. A short path
  // is enough for z near 0 and a hard point near the branch cut needs the default or more.
  const auto zr = pluss::make_series({-0.36});
  const auto zi = pluss::make_series({0.0});
  for (int steps : {1, 4, 64}) {
    const auto w = delay::lambert_w0_complex(zr, zi, steps, 5);
    const std::complex<double> value(w.re.items<double>()[0], w.im.items<double>()[0]);
    std::cout << "path_steps = " << steps << "  residual = " << std::abs(value * std::exp(value) - std::complex<double>(-0.36, 0.0)) << "\n";
  }
}
```

Output

```text
path_steps = 1  residual = 0.0000000000
path_steps = 4  residual = 0.0000000000
path_steps = 64  residual = 0.0000000000
```
<!-- /example -->

## See Also

- [`delay::rightmost_root`](rightmost_root.md) uses this function to find the characteristic root of a delay equation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nicholson_equilibrium.html">
    <span class="label">Previous</span>
    <span class="title">nicholson_equilibrium</span>
  </a>
  <a class="next-link" href="rightmost_root.html">
    <span class="label">Next</span>
    <span class="title">rightmost_root</span>
  </a>
</div>
<!-- apiref:nav:end -->
