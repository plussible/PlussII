# `hemo::windkessel3_impedance`

[Back to Haemodynamics](../hemodynamics.md)

The input impedance of a three-element Windkessel: a characteristic impedance in series with the two-element load.

## Signature

```cpp
hemo::Complex hemo::windkessel3_impedance(
    const pluss::Series& omega,
    const Coeff& characteristic,
    const Coeff& resistance,
    const Coeff& compliance);
```

## What It Does

The three-element form adds the characteristic impedance `Zc` of the proximal aorta in series with the resistance-compliance load:

```{math}
Z(\omega) = Z_c + \frac{R}{1 + i\,\omega R C}.
```

At zero frequency the impedance is `Zc + R`, and at high frequency it tends to `Zc`, which is how the characteristic impedance is read from a measured spectrum. The extra element removes the unrealistic zero high-frequency impedance of the two-element model.

## Parameters

`omega`
: Angular frequencies in rad/s, any shape.

`characteristic`
: Characteristic impedance `Zc`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`resistance`
: Peripheral resistance `R`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`compliance`
: Compliance `C`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

## Returns

A `hemo::Complex` shaped like `omega`: `re` is `Zc + Re(Z2)`, and `im` is the imaginary part of the two-element impedance, which `Zc` does not change.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

The two limits: `Zc + R` at zero frequency and `Zc` at a very high frequency.

<!-- example: natsci/reference/hemodynamics/windkessel3_impedance_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto z = hemo::windkessel3_impedance(pluss::make_series({0.0, 1e6}), 0.05, 1.0, 1.5);
  out.writeln("omega  =", std::vector<double>{0.0, 1e6});
  out.writeln("Re Z   =", z.re.items<double>(), " (Zc + R = 1.05 at omega = 0, Zc = 0.05 at the high frequency)");
  out.writeln("|Im Z| =", z.im.abs().items<double>());
}
```

Output

```text
omega  = [0.000000, 1000000.000000]
Re Z   = [1.050000, 0.050000]  (Zc + R = 1.05 at omega = 0, Zc = 0.05 at the high frequency)
|Im Z| = [0.000000, 0.000001]
```
<!-- /example -->

### Example 2

A frequency sweep: the real part falls from `Zc + R` to `Zc` while the imaginary part passes through a minimum.

<!-- example: natsci/reference/hemodynamics/windkessel3_impedance_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto omega = pluss::make_series({0.0, 0.5, 1.0, 2.0, 5.0, 20.0});
  const auto z = hemo::windkessel3_impedance(omega, 0.1, 1.0, 1.0);
  out.writeln("omega =", omega.items<double>());
  out.writeln("Re Z  =", z.re.items<double>());
  out.writeln("Im Z  =", z.im.items<double>());
}
```

Output

```text
omega = [0.0000, 0.5000, 1.0000, 2.0000, 5.0000, 20.0000]
Re Z  = [1.1000, 0.9000, 0.6000, 0.3000, 0.1385, 0.1025]
Im Z  = [0.0000, -0.4000, -0.5000, -0.4000, -0.1923, -0.0499]
```
<!-- /example -->

### Example 3

The characteristic impedance shifts the real part and leaves the imaginary part alone: three values of `Zc` at one frequency.

<!-- example: natsci/reference/hemodynamics/windkessel3_impedance_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto omega = pluss::make_series({3.0, 3.0, 3.0});
  const auto zc = pluss::make_series({0.0, 0.1, 0.3});
  const auto z = hemo::windkessel3_impedance(omega, zc, 1.0, 0.5);
  out.writeln("Zc   =", zc.items<double>());
  out.writeln("Re Z =", z.re.items<double>());
  out.writeln("Im Z =", z.im.items<double>());
}
```

Output

```text
Zc   = [0.000000, 0.100000, 0.300000]
Re Z = [0.307692, 0.407692, 0.607692]
Im Z = [-0.461538, -0.461538, -0.461538]
```
<!-- /example -->

## See Also

- [`hemo::windkessel2_impedance`](windkessel2_impedance.md) is the model without `Zc`.
- [`hemo::windkessel_capacitor_step`](windkessel_capacitor_step.md) advances the capacitor pressure of this model.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="windkessel2_impedance.html">
    <span class="label">Previous</span>
    <span class="title">windkessel2_impedance</span>
  </a>
  <a class="next-link" href="windkessel_capacitor_step.html">
    <span class="label">Next</span>
    <span class="title">windkessel_capacitor_step</span>
  </a>
</div>
<!-- apiref:nav:end -->
