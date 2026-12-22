# `thermo::enthalpy`

[Back to The ideal gas](../ideal_gas.md)

The specific enthalpy of a calorically perfect gas.

## Signature

```cpp
template <QuantityRep HeatRep, QuantityRep TemperatureRep>
auto thermo::enthalpy(
    const common::Quantity<thermo::SpecificHeat, HeatRep>& cp,
    const common::TemperaturePoint<TemperatureRep>& temperature);
```

## What It Does

The specific enthalpy {math}`h = c_p T`, measured from absolute zero, in J/kg. It is the stored energy plus the work needed to make room for the gas, {math}`h = e + R_s T`, and the heat taken in at constant pressure is the change in enthalpy.

## Parameters

`cp`
: The specific heat at constant pressure; positive.

`temperature`
: The absolute temperature, positive in kelvin.

`HeatRep`, `TemperatureRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<SpecificEnergy>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when `cp` or the temperature is not finite and positive.

## Practical Examples

### Example 1

Air at 15 degrees Celsius.

<!-- example: natsci/reference/ideal_gas/enthalpy_1.cpp -->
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
  const auto h = thermo::enthalpy(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("h =", h.si_value() / 1000.0, " kJ/kg;  cp T =", 1004.6662 * 288.15 / 1000.0);
}
```

Output

```text
h = 289.4946  kJ/kg;  cp T = 289.4946
```
<!-- /example -->

### Example 2

The enthalpy exceeds the energy by `Rs T`, the work of pushing the atmosphere aside.

<!-- example: natsci/reference/ideal_gas/enthalpy_2.cpp -->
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
  const auto t = TemperaturePoint<>::from_si(400.0);
  const auto h = thermo::enthalpy(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), t).si_value();
  const auto e = thermo::energy(ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), t).si_value();
  out.writeln("h - e =", h - e, " J/kg;  Rs T =", 287.0475 * 400.0, " J/kg");
}
```

Output

```text
h - e = 114819.000  J/kg;  Rs T = 114819.000  J/kg
```
<!-- /example -->

### Example 3

Lanes: the heat needed to warm a kilogram of air at constant pressure from 300 K to each of three temperatures is the change in enthalpy.

<!-- example: natsci/reference/ideal_gas/enthalpy_3.cpp -->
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
  const auto h = thermo::enthalpy(SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({1004.6662, 1004.6662, 1004.6662})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({400.0, 500.0, 600.0}))).si_value();
  const auto h0 = thermo::enthalpy(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), TemperaturePoint<>::from_si(300.0)).si_value();
  out.writeln("heat (kJ/kg) =", h.sub(h0).div(1000.0).items<double>(), "; cp dT (kJ/kg) =", pluss::make_series({400.0, 500.0, 600.0}).sub(300.0).mul(1004.6662 / 1000.0).items<double>());
}
```

Output

```text
heat (kJ/kg) = [100.4666, 200.9332, 301.3999] ; cp dT (kJ/kg) = [100.4666, 200.9332, 301.3999]
```
<!-- /example -->

### Example 4

A heat capacity of zero is rejected.

<!-- example: natsci/reference/ideal_gas/enthalpy_4.cpp -->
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
    thermo::enthalpy(ScalarQuantity<thermo::SpecificHeat>::from_si(0.0), TemperaturePoint<>::from_si(300.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::enthalpy: cp must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::energy`](energy.md) is the stored energy.
- [`thermo::cp`](cp.md) gives the capacity.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="energy.html">
    <span class="label">Previous</span>
    <span class="title">energy</span>
  </a>
  <a class="next-link" href="sound_speed.html">
    <span class="label">Next</span>
    <span class="title">sound_speed</span>
  </a>
</div>
<!-- apiref:nav:end -->
