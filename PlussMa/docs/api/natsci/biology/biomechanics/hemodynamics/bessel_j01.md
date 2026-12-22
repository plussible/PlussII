# `hemo::bessel_j01`

[Back to Haemodynamics](../hemodynamics.md)

The Bessel functions `J0` and `J1` of complex argument.

## Signature

```cpp
hemo::J01 hemo::bessel_j01(const hemo::Complex& z);
```

## What It Does

Evaluates `J0(z)` and `J1(z)` for complex `z`, held as separate real and imaginary `Series`, by a backward recurrence that is stable for every complex argument, with a series at the origin where the recurrence divides by zero. The Womersley functions use it with `z = Lambda s`, where `Lambda` has equal real and imaginary parts; it is also useful on its own for the real axis (`im = 0`) and for the imaginary axis, where `J0(i y) = I0(y)`.

## Parameters

`z`
: A `hemo::Complex` of two `Series` of the same shape holding `Re z` (`re`) and `Im z` (`im`).

## Returns

A `hemo::J01` with two `hemo::Complex` fields shaped like `z.re`:

| Field | Type | Meaning |
|---|---|---|
| `j0` | `hemo::Complex` | `J0(z)`. |
| `j1` | `hemo::Complex` | `J1(z)`. |

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

Real arguments against known values: `J0(0) = 1`, `J1(0) = 0`, `J0(1) = 0.7651976866`, `J1(1) = 0.4400505857` and the first zero of `J0` at 2.4048255577.

<!-- example: natsci/reference/hemodynamics/bessel_j01_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto x = pluss::make_series({0.0, 1.0, 2.404825557695773});
  const auto b = hemo::bessel_j01({x, x.mul(0.0)});
  out.writeln("x  =", x.items<double>());
  out.writeln("J0 =", b.j0.re.abs().items<double>());
  out.writeln("J1 =", b.j1.re.items<double>());
}
```

Output

```text
x  = [0.0000000000, 1.0000000000, 2.4048255577]
J0 = [1.0000000000, 0.7651976866, 0.0000000000]
J1 = [0.0000000000, 0.4400505857, 0.5191474973]
```
<!-- /example -->

### Example 2

Imaginary arguments: `J0(i y) = I0(y)` is real and grows, `J1(i y) = i I1(y)` is imaginary. At `y = 1`, `I0 = 1.2660658778` and `I1 = 0.5651591040`.

<!-- example: natsci/reference/hemodynamics/bessel_j01_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // J0(i y) = I0(y) is real; J1(i y) = i I1(y) is imaginary.
  const auto y = pluss::make_series({0.5, 1.0, 3.0});
  const auto b = hemo::bessel_j01({y.mul(0.0), y});
  out.writeln("y         =", y.items<double>());
  out.writeln("I0(y)     =", b.j0.re.items<double>());
  out.writeln("|Im J0|   =", b.j0.im.abs().items<double>());
  out.writeln("I1(y)     =", b.j1.im.items<double>());
  out.writeln("|Re J1|   =", b.j1.re.abs().items<double>());
}
```

Output

```text
y         = [0.5000000000, 1.0000000000, 3.0000000000]
I0(y)     = [1.0634833707, 1.2660658778, 4.8807925859]
|Im J0|   = [0.0000000000, 0.0000000000, 0.0000000000]
I1(y)     = [0.2578943054, 0.5651591040, 3.9533702174]
|Re J1|   = [0.0000000000, 0.0000000000, 0.0000000000]
```
<!-- /example -->

### Example 3

The derivative identity `J0'(z) = -J1(z)`, checked by a central difference at a complex point.

<!-- example: natsci/reference/hemodynamics/bessel_j01_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // J0'(z) = -J1(z), checked by a central difference at the complex point z = 1.5 + 0.7 i.
  const double h = 1e-5;
  const auto re = pluss::make_series({1.5}), im = pluss::make_series({0.7});
  const auto plus = hemo::bessel_j01({re.add(h), im});
  const auto minus = hemo::bessel_j01({re.sub(h), im});
  const auto at = hemo::bessel_j01({re, im});
  out.writeln("J0'(z) by central difference : Re =", plus.j0.re.sub(minus.j0.re).div(2.0 * h).items<double>(), " Im =", plus.j0.im.sub(minus.j0.im).div(2.0 * h).items<double>());
  out.writeln("-J1(z)                       : Re =", at.j1.re.neg().items<double>(), " Im =", at.j1.im.neg().items<double>());
}
```

Output

```text
J0'(z) by central difference : Re = [-0.66006938]  Im = [-0.10240696]
-J1(z)                       : Re = [-0.66006938]  Im = [-0.10240696]
```
<!-- /example -->

## See Also

- [`hemo::womersley_velocity`](womersley_velocity.md), [`hemo::womersley_flow`](womersley_flow.md) and [`hemo::womersley_wall_shear`](womersley_wall_shear.md) are built on it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="womersley_wall_shear.html">
    <span class="label">Previous</span>
    <span class="title">womersley_wall_shear</span>
  </a>
  <a class="next-link" href="moens_korteweg.html">
    <span class="label">Next</span>
    <span class="title">moens_korteweg</span>
  </a>
</div>
<!-- apiref:nav:end -->
