# `thermo::pressure`

[Back to The ideal gas](../ideal_gas.md)

The pressure of an ideal gas from amount, temperature and volume, or from density, temperature and gas constant.

## Signature

```cpp
template <QuantityRep AmountRep, QuantityRep TemperatureRep, QuantityRep VolumeRep>
auto thermo::pressure(
    const common::Quantity<common::Amount, AmountRep>& amount,
    const common::TemperaturePoint<TemperatureRep>& temperature,
    const common::Quantity<common::Volume, VolumeRep>& volume);

template <QuantityRep DensityRep, QuantityRep TemperatureRep, QuantityRep GasRep>
auto thermo::pressure(
    const common::Quantity<thermo::MassDensity, DensityRep>& density,
    const common::TemperaturePoint<TemperatureRep>& temperature,
    const common::Quantity<thermo::SpecificGasConstant, GasRep>& gas_constant);
```

## What It Does

The ideal-gas law solved for the pressure. With an amount of gas in moles it is

```{math}
p = \frac{n R T}{V},
```

with the exact molar gas constant {math}`R`; with a density and the specific gas constant of the gas it is {math}`p = \rho R_s T`. The quantities carry their dimension, so a volume cannot be passed where a pressure is wanted, and the temperature is a `TemperaturePoint` that is converted to kelvin once. A `ScalarQuantity` argument gives one state; `SeriesQuantity` arguments give a batch in one call.

## Parameters

`amount`, `volume`
: The amount of gas and the volume it fills; both positive.

`density`, `gas_constant`
: For the second overload, the mass density and the specific gas constant {math}`R_s = R/M`; both positive.

`temperature`
: The absolute temperature, positive in kelvin.

`AmountRep`, `TemperatureRep`, `VolumeRep`, `DensityRep`, `GasRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A pressure, `Quantity<Pressure>`, scalar or series as the arguments are.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when an amount, volume, density, gas constant or temperature is not finite and positive.

## Practical Examples

### Example 1

One mole in 22.4 litres at 0 degrees Celsius: about one atmosphere. The result agrees with {math}`nRT/V` computed by hand.

<!-- example: natsci/reference/ideal_gas/pressure_1.cpp -->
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
  const auto p = thermo::pressure(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from(0.0, common::units::celsius), ScalarQuantity<common::Volume>::from_si(0.0224));
  out.writeln("pressure =", p.si_value(), " Pa;  nRT/V =", 8.31446261815324 * 273.15 / 0.0224, " Pa");
}
```

Output

```text
pressure = 101388.1904  Pa;  nRT/V = 101388.1904  Pa
```
<!-- /example -->

### Example 2

The mass-density form for air at 15 degrees Celsius and `1.225` kg/m^3: it returns the sea-level pressure to within a few pascals.

<!-- example: natsci/reference/ideal_gas/pressure_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto rho = ScalarQuantity<thermo::MassDensity>::from_si(1.225);
  const auto rs = ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475);
  const auto p = thermo::pressure(rho, TemperaturePoint<>::from(15.0, common::units::celsius), rs);
  out.writeln("pressure =", p.si_value(), " Pa;  rho Rs T =", 1.225 * 287.0475 * 288.15, " Pa");
}
```

Output

```text
pressure = 101323.10  Pa;  rho Rs T = 101323.10  Pa
```
<!-- /example -->

### Example 3

Lanes: one call for three temperatures. At fixed amount and volume the pressure is proportional to the temperature, so the ratios to the first lane are the temperature ratios.

<!-- example: natsci/reference/ideal_gas/pressure_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto t = pluss::make_series({300.0, 450.0, 600.0});
  const auto p = thermo::pressure(SeriesQuantity<common::Amount>::from_si(pluss::make_series({2.0, 2.0, 2.0})), TemperaturePoint<pluss::Series>::from_si(t), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.05, 0.05, 0.05}))).si_value();
  out.writeln("pressure (Pa) =", p.items<double>());
  out.writeln("ratio to the first lane =", p.div(p.select(0, 0)).items<double>(), " temperature ratios =", t.div(300.0).items<double>());
}
```

Output

```text
pressure (Pa) = [99773.551, 149660.327, 199547.103]
ratio to the first lane = [1.000, 1.500, 2.000]  temperature ratios = [1.000, 1.500, 2.000]
```
<!-- /example -->

### Example 4

A volume of zero and a negative density are rejected.

<!-- example: natsci/reference/ideal_gas/pressure_4.cpp -->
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
    thermo::pressure(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    thermo::pressure(ScalarQuantity<thermo::MassDensity>::from_si(-1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::pressure: volume must be finite and positive
natsci::thermo::pressure: density must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::volume`](volume.md), [`thermo::temp`](temp.md) and [`thermo::moles`](moles.md) solve the same law for the other variable.
- [`thermo::density`](density.md) is the mass-density form solved for density.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="volume.html">
    <span class="label">Next</span>
    <span class="title">volume</span>
  </a>
</div>
<!-- apiref:nav:end -->
