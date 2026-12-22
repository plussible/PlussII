# `thermo::kappa`

[Back to The ideal gas](../ideal_gas.md)

The isothermal compressibility of an ideal gas.

## Signature

```cpp
template <QuantityRep Rep>
auto thermo::kappa(
    const common::Quantity<common::Pressure, Rep>& pressure);
```

## What It Does

The fractional change of volume per unit rise of pressure at constant temperature, {math}`\kappa = -\frac{1}{V}\frac{\partial V}{\partial p} = 1/p` for an ideal gas, in 1/Pa. A gas under high pressure is stiffer.

## Parameters

`pressure`
: The pressure; positive.

`Rep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<Compressibility>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the pressure is not finite and positive.

## Practical Examples

### Example 1

At sea-level pressure the compressibility is about `9.87` per megapascal.

<!-- example: natsci/reference/ideal_gas/kappa_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln("kappa =", thermo::kappa(ScalarQuantity<common::Pressure>::from_si(101325.0)).si_value() * 1.0e6, " 1/MPa");
}
```

Output

```text
kappa = 9.8692  1/MPa
```
<!-- /example -->

### Example 2

Lanes: the compressibility at 1, 10 and 100 atmospheres; the product `kappa p` is 1.

<!-- example: natsci/reference/ideal_gas/kappa_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.sci(4));
  const auto p = pluss::make_series({101325.0, 1013250.0, 10132500.0});
  const auto k = thermo::kappa(SeriesQuantity<common::Pressure>::from_si(p)).si_value();
  out.writeln("kappa (1/Pa) =", k.items<double>(), " kappa p =", k.mul(p).items<double>());
}
```

Output

```text
kappa (1/Pa) = [9.8692e-06, 9.8692e-07, 9.8692e-08]  kappa p = [1.0000e+00, 1.0000e+00, 1.0000e+00]
```
<!-- /example -->

### Example 3

The same value from a finite difference of the volume of one mole at 300 K, between 100 kPa and 100.1 kPa.

<!-- example: natsci/reference/ideal_gas/kappa_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.sci(4));
  const auto amount = ScalarQuantity<common::Amount>::from_si(1.0);
  const auto t = TemperaturePoint<>::from_si(300.0);
  const double v1 = thermo::volume(amount, t, ScalarQuantity<common::Pressure>::from_si(100000.0)).si_value();
  const double v2 = thermo::volume(amount, t, ScalarQuantity<common::Pressure>::from_si(100100.0)).si_value();
  out.writeln("finite difference =", -(v2 - v1) / (0.5 * (v1 + v2)) / 100.0, " 1/Pa;  kappa(100.05 kPa) =", thermo::kappa(ScalarQuantity<common::Pressure>::from_si(100050.0)).si_value(), " 1/Pa");
}
```

Output

```text
finite difference = 9.9950e-06  1/Pa;  kappa(100.05 kPa) = 9.9950e-06  1/Pa
```
<!-- /example -->

### Example 4

A pressure of zero is rejected.

<!-- example: natsci/reference/ideal_gas/kappa_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  try {
    thermo::kappa(ScalarQuantity<common::Pressure>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::kappa: pressure must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::beta`](beta.md) is the expansion coefficient.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sound_speed.html">
    <span class="label">Previous</span>
    <span class="title">sound_speed</span>
  </a>
  <a class="next-link" href="beta.html">
    <span class="label">Next</span>
    <span class="title">beta</span>
  </a>
</div>
<!-- apiref:nav:end -->
