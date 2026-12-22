# `thermo::temp`

[Back to The ideal gas](../ideal_gas.md)

The temperature of an ideal gas from pressure, volume and amount.

## Signature

```cpp
template <QuantityRep PressureRep, QuantityRep VolumeRep, QuantityRep AmountRep>
auto thermo::temp(
    const common::Quantity<common::Pressure, PressureRep>& pressure,
    const common::Quantity<common::Volume, VolumeRep>& volume,
    const common::Quantity<common::Amount, AmountRep>& amount);
```

## What It Does

The ideal-gas law solved for the temperature, {math}`T = pV/(nR)`, returned as a `TemperaturePoint` in kelvin so it can go straight into the other functions.

## Parameters

`pressure`, `volume`, `amount`
: The state of the gas; all positive.

`PressureRep`, `VolumeRep`, `AmountRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `TemperaturePoint` (kelvin).

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when a pressure, volume or amount is not finite and positive.

## Practical Examples

### Example 1

The temperature of one mole at 101.325 kPa in 22.414 litres: about 273 K.

<!-- example: natsci/reference/ideal_gas/temp_1.cpp -->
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
  const auto t = thermo::temp(ScalarQuantity<common::Pressure>::from_si(101325.0), ScalarQuantity<common::Volume>::from_si(0.022414), ScalarQuantity<common::Amount>::from_si(1.0));
  out.writeln("T =", t.si_value(), " K;  pV/(nR) =", 101325.0 * 0.022414 / 8.31446261815324, " K");
}
```

Output

```text
T = 273.1504  K;  pV/(nR) = 273.1504  K
```
<!-- /example -->

### Example 2

Round trip: the pressure from a temperature, and the temperature back from that pressure.

<!-- example: natsci/reference/ideal_gas/temp_2.cpp -->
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
  const auto t0 = TemperaturePoint<>::from(80.0, common::units::celsius);
  const auto n = ScalarQuantity<common::Amount>::from_si(3.0);
  const auto v = ScalarQuantity<common::Volume>::from_si(0.1);
  const auto p = thermo::pressure(n, t0, v);
  out.writeln("pressure =", p.si_value(), " Pa, recovered T =", thermo::temp(p, v, n).si_value(), " K, started at", t0.si_value(), " K");
}
```

Output

```text
pressure = 88087.5742  Pa, recovered T = 353.1500  K, started at 353.1500  K
```
<!-- /example -->

### Example 3

Lanes: a heating curve at constant volume. Temperature rises in proportion to pressure.

<!-- example: natsci/reference/ideal_gas/temp_3.cpp -->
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
  const auto p = pluss::make_series({100000.0, 150000.0, 200000.0, 300000.0});
  const auto t = thermo::temp(SeriesQuantity<common::Pressure>::from_si(p), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.02, 0.02, 0.02, 0.02})), SeriesQuantity<common::Amount>::from_si(pluss::make_series({1.0, 1.0, 1.0, 1.0}))).si_value();
  out.writeln("T (K) =", t.items<double>());
  out.writeln("T / p (K/Pa) =", t.div(p).items<double>());
}
```

Output

```text
T (K) = [240.54471, 360.81707, 481.08942, 721.63413]
T / p (K/Pa) = [0.00241, 0.00241, 0.00241, 0.00241]
```
<!-- /example -->

### Example 4

A volume that is not positive is rejected.

<!-- example: natsci/reference/ideal_gas/temp_4.cpp -->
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
    thermo::temp(ScalarQuantity<common::Pressure>::from_si(101325.0), ScalarQuantity<common::Volume>::from_si(-1.0), ScalarQuantity<common::Amount>::from_si(1.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::temp: volume must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::pressure`](pressure.md), [`thermo::volume`](volume.md) and [`thermo::moles`](moles.md) solve the same law for the other variables.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="volume.html">
    <span class="label">Previous</span>
    <span class="title">volume</span>
  </a>
  <a class="next-link" href="moles.html">
    <span class="label">Next</span>
    <span class="title">moles</span>
  </a>
</div>
<!-- apiref:nav:end -->
