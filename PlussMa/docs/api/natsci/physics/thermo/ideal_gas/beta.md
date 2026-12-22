# `thermo::beta`

[Back to The ideal gas](../ideal_gas.md)

The thermal expansion coefficient of an ideal gas.

## Signature

```cpp
template <QuantityRep Rep>
auto thermo::beta(
    const common::TemperaturePoint<Rep>& temperature);
```

## What It Does

The fractional change of volume per kelvin at constant pressure, {math}`\beta = \frac{1}{V}\frac{\partial V}{\partial T} = 1/T` for an ideal gas, in 1/K.

## Parameters

`temperature`
: The absolute temperature, positive in kelvin.

`Rep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<Expansion>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the temperature is not finite and positive.

## Practical Examples

### Example 1

At 0 degrees Celsius the coefficient is `1/273.15`, the familiar `0.00366` per kelvin.

<!-- example: natsci/reference/ideal_gas/beta_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("beta =", thermo::beta(TemperaturePoint<>::from(0.0, common::units::celsius)).si_value(), " 1/K;  1/273.15 =", 1.0 / 273.15);
}
```

Output

```text
beta = 0.003661  1/K;  1/273.15 = 0.003661
```
<!-- /example -->

### Example 2

Lanes: `beta T` is 1 at every temperature.

<!-- example: natsci/reference/ideal_gas/beta_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto t = pluss::make_series({200.0, 300.0, 600.0, 1200.0});
  const auto b = thermo::beta(TemperaturePoint<pluss::Series>::from_si(t)).si_value();
  out.writeln("beta (1/K) =", b.items<double>(), " beta T =", b.mul(t).items<double>());
}
```

Output

```text
beta (1/K) = [0.00500, 0.00333, 0.00167, 0.00083]  beta T = [1.00000, 1.00000, 1.00000, 1.00000]
```
<!-- /example -->

### Example 3

The same value from a finite difference of the volume of one mole at 101.325 kPa between 299 K and 301 K.

<!-- example: natsci/reference/ideal_gas/beta_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto amount = ScalarQuantity<common::Amount>::from_si(1.0);
  const auto p = ScalarQuantity<common::Pressure>::from_si(101325.0);
  const double v1 = thermo::volume(amount, TemperaturePoint<>::from_si(299.0), p).si_value();
  const double v2 = thermo::volume(amount, TemperaturePoint<>::from_si(301.0), p).si_value();
  out.writeln("finite difference =", (v2 - v1) / (0.5 * (v1 + v2)) / 2.0, " 1/K;  beta(300 K) =", thermo::beta(TemperaturePoint<>::from_si(300.0)).si_value(), " 1/K");
}
```

Output

```text
finite difference = 0.00333333  1/K;  beta(300 K) = 0.00333333  1/K
```
<!-- /example -->

### Example 4

A temperature of zero kelvin is rejected.

<!-- example: natsci/reference/ideal_gas/beta_4.cpp -->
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
    thermo::beta(TemperaturePoint<>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::beta: temperature must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::kappa`](kappa.md) is the compressibility.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kappa.html">
    <span class="label">Previous</span>
    <span class="title">kappa</span>
  </a>
  <a class="next-link" href="delta_e.html">
    <span class="label">Next</span>
    <span class="title">delta_e</span>
  </a>
</div>
<!-- apiref:nav:end -->
