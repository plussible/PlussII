# `thermo::energy`

[Back to The ideal gas](../ideal_gas.md)

The internal energy of a calorically perfect gas per unit mass.

## Signature

```cpp
template <QuantityRep HeatRep, QuantityRep TemperatureRep>
auto thermo::energy(
    const common::Quantity<thermo::SpecificHeat, HeatRep>& cv,
    const common::TemperaturePoint<TemperatureRep>& temperature);
```

## What It Does

The specific internal energy {math}`e = c_v T`, measured from absolute zero, in J/kg. Differences between two temperatures give the change in stored energy per kilogram.

## Parameters

`cv`
: The specific heat at constant volume; positive.

`temperature`
: The absolute temperature, positive in kelvin.

`HeatRep`, `TemperatureRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<SpecificEnergy>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when `cv` or the temperature is not finite and positive.

## Practical Examples

### Example 1

Air at 15 degrees Celsius.

<!-- example: natsci/reference/ideal_gas/energy_1.cpp -->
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
  const auto e = thermo::energy(ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("e =", e.si_value() / 1000.0, " kJ/kg;  cv T =", 717.6187 * 288.15 / 1000.0);
}
```

Output

```text
e = 206.7818  kJ/kg;  cv T = 206.7818
```
<!-- /example -->

### Example 2

Lanes: the energy at three temperatures. Dividing by `cv` gives the temperatures back.

<!-- example: natsci/reference/ideal_gas/energy_2.cpp -->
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
  const auto e = thermo::energy(SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({717.6187, 717.6187, 717.6187})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 400.0, 500.0}))).si_value();
  out.writeln("e (kJ/kg) =", e.div(1000.0).items<double>());
  out.writeln("e / cv (K) =", e.div(717.6187).items<double>());
}
```

Output

```text
e (kJ/kg) = [215.2856, 287.0475, 358.8093]
e / cv (K) = [300.0000, 400.0000, 500.0000]
```
<!-- /example -->

### Example 3

A temperature below absolute zero is rejected.

<!-- example: natsci/reference/ideal_gas/energy_3.cpp -->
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
    thermo::energy(ScalarQuantity<thermo::SpecificHeat>::from_si(717.0), TemperaturePoint<>::from_si(-3.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::energy: temperature must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::enthalpy`](enthalpy.md) is the energy plus the flow work.
- [`thermo::cv`](cv.md) gives the capacity.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="heat_ratio.html">
    <span class="label">Previous</span>
    <span class="title">heat_ratio</span>
  </a>
  <a class="next-link" href="enthalpy.html">
    <span class="label">Next</span>
    <span class="title">enthalpy</span>
  </a>
</div>
<!-- apiref:nav:end -->
