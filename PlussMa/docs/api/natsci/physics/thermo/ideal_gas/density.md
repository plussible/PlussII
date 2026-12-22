# `thermo::density`

[Back to The ideal gas](../ideal_gas.md)

The density of an ideal gas from pressure, temperature and specific gas constant.

## Signature

```cpp
template <QuantityRep PressureRep, QuantityRep TemperatureRep, QuantityRep GasRep>
auto thermo::density(
    const common::Quantity<common::Pressure, PressureRep>& pressure,
    const common::TemperaturePoint<TemperatureRep>& temperature,
    const common::Quantity<thermo::SpecificGasConstant, GasRep>& gas_constant);
```

## What It Does

The ideal-gas law per unit mass solved for the density, {math}`\rho = p/(R_s T)`.

## Parameters

`pressure`
: The pressure; positive.

`temperature`
: The absolute temperature, positive in kelvin.

`gas_constant`
: The specific gas constant, positive; see [`thermo::gas_const`](gas_const.md).

`PressureRep`, `TemperatureRep`, `GasRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<MassDensity>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the pressure, temperature or gas constant is not finite and positive.

## Practical Examples

### Example 1

Air at sea-level pressure and 15 degrees Celsius: the standard density `1.225` kg/m^3.

<!-- example: natsci/reference/ideal_gas/density_1.cpp -->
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
  const auto rho = thermo::density(ScalarQuantity<common::Pressure>::from_si(101325.0), TemperaturePoint<>::from(15.0, common::units::celsius), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475));
  out.writeln("density =", rho.si_value(), " kg/m^3;  p/(Rs T) =", 101325.0 / (287.0475 * 288.15));
}
```

Output

```text
density = 1.22502  kg/m^3;  p/(Rs T) = 1.22502
```
<!-- /example -->

### Example 2

Lanes: the density falls with height. Pressure and temperature at 0, 5 and 10 km in the standard atmosphere.

<!-- example: natsci/reference/ideal_gas/density_2.cpp -->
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
  const auto rho = thermo::density(SeriesQuantity<common::Pressure>::from_si(pluss::make_series({101325.0, 54048.3, 26436.3})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({288.15, 255.65, 223.15})), SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0475, 287.0475, 287.0475})));
  out.writeln("density (kg/m^3) =", rho.si_value().items<double>(), "; tabulated values 1.2250, 0.7364, 0.4127 (the table rounds the gas constant)");
}
```

Output

```text
density (kg/m^3) = [1.2250, 0.7365, 0.4127] ; tabulated values 1.2250, 0.7364, 0.4127 (the table rounds the gas constant)
```
<!-- /example -->

### Example 3

Round trip with `thermo::pressure`: the pressure from the density, then the density back.

<!-- example: natsci/reference/ideal_gas/density_3.cpp -->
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
  const auto rs = ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475);
  const auto t = TemperaturePoint<>::from_si(350.0);
  const auto p = thermo::pressure(ScalarQuantity<thermo::MassDensity>::from_si(0.9), t, rs);
  out.writeln("pressure =", p.si_value(), " Pa, density back =", thermo::density(p, t, rs).si_value(), " kg/m^3, started at 0.9");
}
```

Output

```text
pressure = 90419.96250  Pa, density back = 0.90000  kg/m^3, started at 0.9
```
<!-- /example -->

### Example 4

A pressure that is not positive is rejected.

<!-- example: natsci/reference/ideal_gas/density_4.cpp -->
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
    thermo::density(ScalarQuantity<common::Pressure>::from_si(-1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::density: pressure must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::pressure`](pressure.md) is the same law solved for pressure.
- [`thermo::gas_const`](gas_const.md) gives the gas constant.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gas_const.html">
    <span class="label">Previous</span>
    <span class="title">gas_const</span>
  </a>
  <a class="next-link" href="cv.html">
    <span class="label">Next</span>
    <span class="title">cv</span>
  </a>
</div>
<!-- apiref:nav:end -->
