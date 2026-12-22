# `thermo::gas_const`

[Back to The ideal gas](../ideal_gas.md)

The specific gas constant of a gas from its molar mass.

## Signature

```cpp
template <QuantityRep Rep>
auto thermo::gas_const(
    const common::Quantity<thermo::MolarMass, Rep>& molar_mass);
```

## What It Does

The specific gas constant {math}`R_s = R/M`, the molar gas constant divided by the molar mass, in J/(kg K). It is the constant of the ideal-gas law written per kilogram, {math}`p = \rho R_s T`, and it fixes the specific heats once the heat ratio is known.

## Parameters

`molar_mass`
: The molar mass in kg/mol; positive.

`Rep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<SpecificGasConstant>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the molar mass is not finite and positive.

## Practical Examples

### Example 1

Air, `0.02896546` kg/mol: about 287 J/(kg K).

<!-- example: natsci/reference/ideal_gas/gas_const_1.cpp -->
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
  out.writeln("R_s(air) =", thermo::gas_const(ScalarQuantity<thermo::MolarMass>::from_si(0.02896546)).si_value(), " J/(kg K);  R/M =", 8.31446261815324 / 0.02896546);
}
```

Output

```text
R_s(air) = 287.0475  J/(kg K);  R/M = 287.0475
```
<!-- /example -->

### Example 2

Lanes: hydrogen, helium, nitrogen and carbon dioxide in one call. Light gases have the large constants.

<!-- example: natsci/reference/ideal_gas/gas_const_2.cpp -->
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
  const auto m = pluss::make_series({0.00201588, 0.0040026, 0.0280134, 0.0440095});
  const auto r = thermo::gas_const(SeriesQuantity<thermo::MolarMass>::from_si(m)).si_value();
  out.writeln("R_s (J/(kg K)) =", r.items<double>());
  out.writeln("R_s M (the molar constant) =", r.mul(m).items<double>());
}
```

Output

```text
R_s (J/(kg K)) = [4124.4829, 2077.2654, 296.8031, 188.9243]
R_s M (the molar constant) = [8.3145, 8.3145, 8.3145, 8.3145]
```
<!-- /example -->

### Example 3

The constant fixes the density of each gas under the same conditions: lighter gases are less dense. The density at 101.325 kPa and 273.15 K of hydrogen and nitrogen.

<!-- example: natsci/reference/ideal_gas/gas_const_3.cpp -->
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
  const auto m = pluss::make_series({0.00201588, 0.0280134});
  const auto r = thermo::gas_const(SeriesQuantity<thermo::MolarMass>::from_si(m));
  const auto rho = thermo::density(SeriesQuantity<common::Pressure>::from_si(pluss::make_series({101325.0, 101325.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({273.15, 273.15})), r);
  out.writeln("density (kg/m^3) =", rho.si_value().items<double>());
}
```

Output

```text
density (kg/m^3) = [0.08994, 1.24982]
```
<!-- /example -->

### Example 4

A molar mass of zero is rejected.

<!-- example: natsci/reference/ideal_gas/gas_const_4.cpp -->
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
    thermo::gas_const(ScalarQuantity<thermo::MolarMass>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::gas_const: molar mass must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::cv`](cv.md) and [`thermo::cp`](cp.md) turn it into heat capacities.
- [`thermo::density`](density.md) and [`thermo::sound_speed`](sound_speed.md) take it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="moles.html">
    <span class="label">Previous</span>
    <span class="title">moles</span>
  </a>
  <a class="next-link" href="density.html">
    <span class="label">Next</span>
    <span class="title">density</span>
  </a>
</div>
<!-- apiref:nav:end -->
