# `thermo::sound_speed`

[Back to The ideal gas](../ideal_gas.md)

The speed of sound in an ideal gas.

## Signature

```cpp
template <QuantityRep RatioRep, QuantityRep GasRep, QuantityRep TemperatureRep>
auto thermo::sound_speed(
    const common::Quantity<common::Dimensionless, RatioRep>& gamma,
    const common::Quantity<thermo::SpecificGasConstant, GasRep>& gas_constant,
    const common::TemperaturePoint<TemperatureRep>& temperature);
```

## What It Does

The speed of small pressure waves, {math}`a = \sqrt{\gamma R_s T}`. It depends on the gas and its temperature only, not on its pressure.

## Parameters

`gamma`
: The heat ratio; above one.

`gas_constant`
: The specific gas constant; positive.

`temperature`
: The absolute temperature, positive in kelvin.

`RatioRep`, `GasRep`, `TemperatureRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<Speed>`, in m/s.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the heat ratio is not above one, or the gas constant or temperature is not finite and positive.

## Practical Examples

### Example 1

Air at 15 degrees Celsius: `340.29` m/s.

<!-- example: natsci/reference/ideal_gas/sound_speed_1.cpp -->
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
  const auto a = thermo::sound_speed(ScalarQuantity<common::Dimensionless>::from_si(1.4), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("a =", a.si_value(), " m/s;  sqrt(gamma Rs T) =", std::sqrt(1.4 * 287.0475 * 288.15));
}
```

Output

```text
a = 340.2908  m/s;  sqrt(gamma Rs T) = 340.2908
```
<!-- /example -->

### Example 2

Lanes: the speed rises with the square root of the temperature, so four times the temperature doubles it.

<!-- example: natsci/reference/ideal_gas/sound_speed_2.cpp -->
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
  const auto a = thermo::sound_speed(SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.4, 1.4, 1.4})), SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0, 287.0, 287.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({250.0, 500.0, 1000.0}))).si_value();
  out.writeln("a (m/s) =", a.items<double>(), " ratios to the first =", a.div(a.select(0, 0)).items<double>());
}
```

Output

```text
a (m/s) = [316.9385, 448.2187, 633.8770]  ratios to the first = [1.0000, 1.4142, 2.0000]
```
<!-- /example -->

### Example 3

At the same temperature a light gas carries sound faster: air, helium and carbon dioxide at 300 K.

<!-- example: natsci/reference/ideal_gas/sound_speed_3.cpp -->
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
  const auto rs = thermo::gas_const(SeriesQuantity<thermo::MolarMass>::from_si(pluss::make_series({0.02896546, 0.0040026, 0.0440095})));
  const auto a = thermo::sound_speed(SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.4, 1.667, 1.289})), rs, TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})));
  out.writeln("a (m/s) =", a.si_value().items<double>());
}
```

Output

```text
a (m/s) = [347.22, 1019.24, 270.29]
```
<!-- /example -->

### Example 4

A heat ratio of one is rejected.

<!-- example: natsci/reference/ideal_gas/sound_speed_4.cpp -->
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
    thermo::sound_speed(ScalarQuantity<common::Dimensionless>::from_si(1.0), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0), TemperaturePoint<>::from_si(300.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::sound_speed: heat ratio must be finite and greater than one
```
<!-- /example -->

## See Also

- [`thermo::gas_const`](gas_const.md) and [`thermo::heat_ratio`](heat_ratio.md) give its inputs.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="enthalpy.html">
    <span class="label">Previous</span>
    <span class="title">enthalpy</span>
  </a>
  <a class="next-link" href="kappa.html">
    <span class="label">Next</span>
    <span class="title">kappa</span>
  </a>
</div>
<!-- apiref:nav:end -->
