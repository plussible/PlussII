# `hemo::bramwell_hill`

[Back to Haemodynamics](../hemodynamics.md)

The pulse-wave speed from the measured compliance of a vessel.

## Signature

```cpp
pluss::Series hemo::bramwell_hill(
    const pluss::Series& area,
    const Coeff& density,
    const pluss::Series& d_area_d_pressure);
```

## What It Does

Given the lumen area `A` and its change with pressure `dA/dP`, the wave speed is

```{math}
c = \sqrt{\frac{A}{\rho\,\mathrm{d}A/\mathrm{d}P}}.
```

This needs no model of the wall: it uses a measured distensibility directly. For a thin elastic tube it reduces to the Moens-Korteweg speed.

## Parameters

`area`
: Lumen cross-sectional area `A`, any shape.

`density`
: Fluid density `rho`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`d_area_d_pressure`
: Compliance `dA/dP`, positive, shaped like `area`.

## Returns

A `Series` shaped like `area` holding `sqrt(A / (rho dA/dP))`.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

An area of `4.909e-4 m^2` (radius 12.5 mm) with compliance `2.2e-8 m^2/Pa`.

<!-- example: natsci/reference/hemodynamics/bramwell_hill_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto c = hemo::bramwell_hill(pluss::make_series({4.909e-4}), 1060.0, pluss::make_series({2.2e-8}));
  out.writeln("c =", c.items<double>(), "m/s");
}
```

Output

```text
c = [4.588] m/s
```
<!-- /example -->

### Example 2

Agreement with the thin-tube formula: for `A = pi R^2` and `dA/dP = 2 pi R^3 / (E h)` both functions give the same speed.

<!-- example: natsci/reference/hemodynamics/bramwell_hill_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double e = 0.4e6, h = 1.5e-3, rho = 1060.0, r = 12.5e-3;
  const auto bh = hemo::bramwell_hill(pluss::make_series({std::numbers::pi * r * r}), rho, pluss::make_series({2.0 * std::numbers::pi * r * r * r / (e * h)}));
  const auto mk = hemo::moens_korteweg(e, h, rho, pluss::make_series({r}));
  out.writeln("Bramwell-Hill  =", bh.items<double>());
  out.writeln("Moens-Korteweg =", mk.items<double>());
}
```

Output

```text
Bramwell-Hill  = [4.75830951]
Moens-Korteweg = [4.75830951]
```
<!-- /example -->

### Example 3

A stiffer vessel has a smaller compliance and a faster pulse: three values of `dA/dP` at one area.

<!-- example: natsci/reference/hemodynamics/bramwell_hill_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto area = pluss::make_series({4.9e-4, 4.9e-4, 4.9e-4});
  const auto compliance = pluss::make_series({4.0e-8, 2.0e-8, 1.0e-8});
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("dA/dP =", compliance.items<double>());
  out.print_defaults(PrintOptions{}.fixed(3));
  out.writeln("c     =", hemo::bramwell_hill(area, 1060.0, compliance).items<double>(), "m/s");
}
```

Output

```text
dA/dP = [4.0e-08, 2.0e-08, 1.0e-08]
c     = [3.400, 4.808, 6.799] m/s
```
<!-- /example -->

## See Also

- [`hemo::moens_korteweg`](moens_korteweg.md) gives the same speed from wall properties.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="moens_korteweg.html">
    <span class="label">Previous</span>
    <span class="title">moens_korteweg</span>
  </a>
</div>
<!-- apiref:nav:end -->
