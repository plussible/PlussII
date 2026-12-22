# `thermo::volume`

[Back to The ideal gas](../ideal_gas.md)

The volume of an ideal gas from amount, temperature and pressure.

## Signature

```cpp
template <QuantityRep AmountRep, QuantityRep TemperatureRep, QuantityRep PressureRep>
auto thermo::volume(
    const common::Quantity<common::Amount, AmountRep>& amount,
    const common::TemperaturePoint<TemperatureRep>& temperature,
    const common::Quantity<common::Pressure, PressureRep>& pressure);
```

## What It Does

The ideal-gas law solved for the volume, {math}`V = nRT/p`. Use it to size a container, or to find the molar volume at a given state.

## Parameters

`amount`
: The amount of gas in moles; positive.

`temperature`
: The absolute temperature, positive in kelvin.

`pressure`
: The pressure; positive.

`AmountRep`, `TemperatureRep`, `PressureRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A volume, `Quantity<Volume>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the amount, temperature or pressure is not finite and positive.

## Practical Examples

### Example 1

The molar volume at 0 degrees Celsius and 100 kPa, in litres.

<!-- example: natsci/reference/ideal_gas/volume_1.cpp -->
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
  const auto v = thermo::volume(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from(0.0, common::units::celsius), ScalarQuantity<common::Pressure>::from_si(100000.0));
  out.writeln("molar volume =", v.in(common::units::cubic_metre) * 1000.0, " litres;  RT/p =", 8.31446261815324 * 273.15 / 100000.0 * 1000.0, " litres");
}
```

Output

```text
molar volume = 22.7110  litres;  RT/p = 22.7110  litres
```
<!-- /example -->

### Example 2

Lanes: Boyle's law. At a fixed temperature the product of pressure and volume does not depend on the pressure.

<!-- example: natsci/reference/ideal_gas/volume_2.cpp -->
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
  const auto p = pluss::make_series({100000.0, 200000.0, 500000.0});
  const auto v = thermo::volume(SeriesQuantity<common::Amount>::from_si(pluss::make_series({1.0, 1.0, 1.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})), SeriesQuantity<common::Pressure>::from_si(p)).si_value();
  out.writeln("volume (m^3) =", v.items<double>());
  out.writeln("p V (J)      =", p.mul(v).items<double>(), " nRT =", 8.31446261815324 * 300.0);
}
```

Output

```text
volume (m^3) = [0.02494, 0.01247, 0.00499]
p V (J)      = [2494.33879, 2494.33879, 2494.33879]  nRT = 2494.33879
```
<!-- /example -->

### Example 3

The same amount at two temperatures: doubling the kelvin temperature doubles the volume, but doubling the Celsius value does not.

<!-- example: natsci/reference/ideal_gas/volume_3.cpp -->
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
  const auto amount = ScalarQuantity<common::Amount>::from_si(1.0);
  const auto p = ScalarQuantity<common::Pressure>::from_si(101325.0);
  const auto at_25 = thermo::volume(amount, TemperaturePoint<>::from(25.0, common::units::celsius), p).si_value();
  const auto at_50 = thermo::volume(amount, TemperaturePoint<>::from(50.0, common::units::celsius), p).si_value();
  const auto at_596 = thermo::volume(amount, TemperaturePoint<>::from_si(596.3), p).si_value();
  out.writeln("V(50 C) / V(25 C) =", at_50 / at_25, ";  V(596.3 K) / V(298.15 K) =", at_596 / at_25);
}
```

Output

```text
V(50 C) / V(25 C) = 1.0839 ;  V(596.3 K) / V(298.15 K) = 2.0000
```
<!-- /example -->

### Example 4

A pressure of zero is rejected.

<!-- example: natsci/reference/ideal_gas/volume_4.cpp -->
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
    thermo::volume(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Pressure>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::volume: pressure must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::pressure`](pressure.md), [`thermo::temp`](temp.md) and [`thermo::moles`](moles.md) solve the same law for the other variables.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pressure.html">
    <span class="label">Previous</span>
    <span class="title">pressure</span>
  </a>
  <a class="next-link" href="temp.html">
    <span class="label">Next</span>
    <span class="title">temp</span>
  </a>
</div>
<!-- apiref:nav:end -->
