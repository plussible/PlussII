# `thermo::moles`

[Back to The ideal gas](../ideal_gas.md)

The amount of an ideal gas from pressure, volume and temperature.

## Signature

```cpp
template <QuantityRep PressureRep, QuantityRep VolumeRep, QuantityRep TemperatureRep>
auto thermo::moles(
    const common::Quantity<common::Pressure, PressureRep>& pressure,
    const common::Quantity<common::Volume, VolumeRep>& volume,
    const common::TemperaturePoint<TemperatureRep>& temperature);
```

## What It Does

The ideal-gas law solved for the amount, {math}`n = pV/(RT)`. Multiply by a molar mass to get the mass of the gas.

## Parameters

`pressure`, `volume`
: The pressure and the volume of the gas; positive.

`temperature`
: The absolute temperature, positive in kelvin.

`PressureRep`, `VolumeRep`, `TemperatureRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

An amount, `Quantity<Amount>`, in moles.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when a pressure, volume or temperature is not finite and positive.

## Practical Examples

### Example 1

The amount of gas in a 10-litre cylinder at 200 kPa and 20 degrees Celsius.

<!-- example: natsci/reference/ideal_gas/moles_1.cpp -->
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
  const auto n = thermo::moles(ScalarQuantity<common::Pressure>::from_si(200000.0), ScalarQuantity<common::Volume>::from_si(0.01), TemperaturePoint<>::from(20.0, common::units::celsius));
  out.writeln("n =", n.si_value(), " mol;  pV/(RT) =", 200000.0 * 0.01 / (8.31446261815324 * 293.15), " mol");
}
```

Output

```text
n = 0.82055  mol;  pV/(RT) = 0.82055  mol
```
<!-- /example -->

### Example 2

The mass of the gas: the amount times the molar mass of air, `0.02896546` kg/mol.

<!-- example: natsci/reference/ideal_gas/moles_2.cpp -->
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
  const auto n = thermo::moles(ScalarQuantity<common::Pressure>::from_si(101325.0), ScalarQuantity<common::Volume>::from_si(1.0), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("n =", n.si_value(), " mol; mass of a cubic metre of air =", n.si_value() * 0.02896546, " kg (density 1.2250 kg/m^3)");
}
```

Output

```text
n = 42.2925  mol; mass of a cubic metre of air = 1.2250  kg (density 1.2250 kg/m^3)
```
<!-- /example -->

### Example 3

Lanes: the amount in three containers of different size at the same pressure and temperature is in proportion to the volume.

<!-- example: natsci/reference/ideal_gas/moles_3.cpp -->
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
  const auto v = pluss::make_series({0.001, 0.002, 0.004});
  const auto n = thermo::moles(SeriesQuantity<common::Pressure>::from_si(pluss::make_series({101325.0, 101325.0, 101325.0})), SeriesQuantity<common::Volume>::from_si(v), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0}))).si_value();
  out.writeln("n (mol) =", n.items<double>(), " n / V =", n.div(v).items<double>());
}
```

Output

```text
n (mol) = [0.04062, 0.08124, 0.16249]  n / V = [40.62199, 40.62199, 40.62199]
```
<!-- /example -->

### Example 4

A temperature at absolute zero is rejected.

<!-- example: natsci/reference/ideal_gas/moles_4.cpp -->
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
    thermo::moles(ScalarQuantity<common::Pressure>::from_si(101325.0), ScalarQuantity<common::Volume>::from_si(1.0), TemperaturePoint<>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::moles: temperature must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::pressure`](pressure.md), [`thermo::volume`](volume.md) and [`thermo::temp`](temp.md) solve the same law for the other variables.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="temp.html">
    <span class="label">Previous</span>
    <span class="title">temp</span>
  </a>
  <a class="next-link" href="gas_const.html">
    <span class="label">Next</span>
    <span class="title">gas_const</span>
  </a>
</div>
<!-- apiref:nav:end -->
