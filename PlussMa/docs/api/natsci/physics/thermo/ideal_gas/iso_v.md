# `thermo::iso_v`

[Back to The ideal gas](../ideal_gas.md)

Heat, work and stored energy for heating a gas at constant volume.

## Signature

```cpp
template <QuantityRep MassRep, QuantityRep HeatRep, QuantityRep InitialRep, QuantityRep FinalRep>
auto thermo::iso_v(
    const common::Quantity<common::Mass, MassRep>& mass,
    const common::Quantity<thermo::SpecificHeat, HeatRep>& cv,
    const common::TemperaturePoint<InitialRep>& initial_temp,
    const common::TemperaturePoint<FinalRep>& final_temp);
```

## What It Does

A rigid container does no work, so all the heat is stored: {math}`W = 0`, {math}`Q = \Delta U = m c_v (T_2 - T_1)`. The result is a path with the heat, the work, the change in stored energy and the final temperature.

`thermo::IdealPath` with fields:

| Field | Type | Meaning |
|---|---|---|
| `final_temp` | `TemperaturePoint` | The temperature at the end of the path. |
| `work` | `Quantity<Energy>` | The work the gas delivers to its surroundings. |
| `heat` | `Quantity<Energy>` | The heat the gas receives. |
| `delta_u` | `Quantity<Energy>` | The change in the energy the gas stores, `heat - work`. |

## Parameters

`mass`
: The mass of gas; positive.

`cv`
: The specific heat at constant volume; positive.

`initial_temp`, `final_temp`
: The temperatures, positive in kelvin; the final one may be lower (cooling).

`MassRep`, `HeatRep`, `InitialRep`, `FinalRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `thermo::IdealPath`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the mass, `cv` or a temperature is not finite and positive.

## Practical Examples

### Example 1

One kilogram of air heated from 300 K to 400 K: `71 761.87` J of heat, no work.

<!-- example: natsci/reference/ideal_gas/iso_v_1.cpp -->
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
  const auto p = thermo::iso_v(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(400.0));
  out.writeln("heat =", p.heat.si_value(), " J, work =", p.work.si_value(), " J, change in U =", p.delta_u.si_value(), " J, final T =", p.final_temp.si_value(), " K");
}
```

Output

```text
heat = 71761.87  J, work = 0.00  J, change in U = 71761.87  J, final T = 400.00  K
```
<!-- /example -->

### Example 2

Cooling: the heat is negative, the gas gives heat up. The first law `delta_u = heat - work` holds with `thermo::delta_e`.

<!-- example: natsci/reference/ideal_gas/iso_v_2.cpp -->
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
  const auto p = thermo::iso_v(ScalarQuantity<common::Mass>::from_si(2.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from_si(500.0), TemperaturePoint<>::from_si(300.0));
  out.writeln("heat =", p.heat.si_value(), " J;  first law check =", thermo::delta_e(p.heat, p.work).si_value() - p.delta_u.si_value());
}
```

Output

```text
heat = -287047.48  J;  first law check = 0.00
```
<!-- /example -->

### Example 3

Lanes: three masses heated by the same 100 K; the heat is in proportion to the mass.

<!-- example: natsci/reference/ideal_gas/iso_v_3.cpp -->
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
  const auto m = pluss::make_series({1.0, 2.0, 5.0});
  const auto p = thermo::iso_v(SeriesQuantity<common::Mass>::from_si(m), SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({717.6187, 717.6187, 717.6187})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({400.0, 400.0, 400.0})));
  out.writeln("heat (J) =", p.heat.si_value().items<double>(), " heat / mass =", p.heat.si_value().div(m).items<double>());
}
```

Output

```text
heat (J) = [71761.87, 143523.74, 358809.35]  heat / mass = [71761.87, 71761.87, 71761.87]
```
<!-- /example -->

### Example 4

A mass of zero is rejected.

<!-- example: natsci/reference/ideal_gas/iso_v_4.cpp -->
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
    thermo::iso_v(ScalarQuantity<common::Mass>::from_si(0.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.0), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(400.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::iso_v: mass must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::iso_p`](iso_p.md), [`thermo::iso_t`](iso_t.md) and [`thermo::iso_s`](iso_s.md) are the other elementary paths.
- [`thermo::delta_e`](delta_e.md) checks the first law.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pv_work.html">
    <span class="label">Previous</span>
    <span class="title">pv_work</span>
  </a>
  <a class="next-link" href="iso_p.html">
    <span class="label">Next</span>
    <span class="title">iso_p</span>
  </a>
</div>
<!-- apiref:nav:end -->
