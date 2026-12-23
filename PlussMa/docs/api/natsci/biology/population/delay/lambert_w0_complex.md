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
: Number of points on the path from `0` to `z`. More steps are safer for arguments near the cut; the default of 64 suits all the arguments in this reference. An argument of modulus above 30 follows the path only as far as the point of modulus 30 in its direction and then starts from the asymptotic expansion, so the length of the path does not limit how large the argument can be.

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
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // W(z) solves w e^w = z. For real z >= 0 it is real: W(1) is the omega constant 0.5671432904, and W(e) = 1.
  const auto z = pluss::make_series({0.0, 1.0, std::numbers::e});
  const auto w = delay::lambert_w0_complex(z, z.mul(0.0));
  out.writeln("z    =", z.items<double>());
  out.writeln("W    =", w.re.items<double>());
  out.writeln("Im W =", w.im.abs().items<double>());
}
```

Output

```text
z    = [0.0000000000, 1.0000000000, 2.7182818285]
W    = [0.0000000000, 0.5671432904, 1.0000000000]
Im W = [0.0000000000, 0.0000000000, 0.0000000000]
```
<!-- /example -->

### Example 2

Complex and branch-point arguments, each result checked by substituting it back into `w e^w`.

<!-- example: natsci/reference/delay/lambert_w0_complex_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // Complex and negative arguments, including the branch point -1/e where W = -1. Each result is checked by substituting it into w e^w.
  const auto zr = pluss::make_series({0.0, -std::exp(-1.0), -0.2});
  const auto zi = pluss::make_series({1.0, 0.0, 0.0});
  const auto w = delay::lambert_w0_complex(zr, zi);
  const auto value = pluss::series::complex(w.re, w.im);
  const auto z = pluss::series::complex(zr, zi);
  out.writeln("Re W         =", w.re.items<double>());
  out.writeln("Im W         =", w.im.items<double>());
  out.writeln("|w e^w - z|  =", value.mul(value.exp()).sub(z).abs().items<double>());
}
```

Output

```text
Re W         = [0.3746990207, -0.9999999804, -0.2591711018]
Im W         = [0.5764127230, 0.0000000123, 0.0000000000]
|w e^w - z|  = [0.0000000000, 0.0000000000, 0.0000000000]
```
<!-- /example -->

### Example 3

The path length: even one step reaches full accuracy for an easy argument, because the final polish does the work.

<!-- example: natsci/reference/delay/lambert_w0_complex_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // path_steps is the number of points on the path from 0 to z; the final polish does the work, so even one step reaches full accuracy.
  const auto zr = pluss::make_series({-0.36});
  const auto zi = pluss::make_series({0.0});
  const auto z = pluss::series::complex(zr, zi);
  for (int steps : {1, 4, 64}) {
    const auto w = delay::lambert_w0_complex(zr, zi, steps, 5);
    const auto value = pluss::series::complex(w.re, w.im);
    out.writeln("path_steps =", steps, " residual =", value.mul(value.exp()).sub(z).abs().amax().item<double>());
  }
}
```

Output

```text
path_steps = 1  residual = 5.55e-17
path_steps = 4  residual = 5.55e-17
path_steps = 64  residual = 5.55e-17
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
