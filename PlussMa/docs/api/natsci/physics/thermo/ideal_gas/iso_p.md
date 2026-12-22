# `thermo::iso_p`

[Back to The ideal gas](../ideal_gas.md)

Heat, work and stored energy for heating a gas at constant pressure.

## Signature

```cpp
template <QuantityRep MassRep, QuantityRep CpRep, QuantityRep CvRep, QuantityRep InitialRep, QuantityRep FinalRep>
auto thermo::iso_p(
    const common::Quantity<common::Mass, MassRep>& mass,
    const common::Quantity<thermo::SpecificHeat, CpRep>& cp,
    const common::Quantity<thermo::SpecificHeat, CvRep>& cv,
    const common::TemperaturePoint<InitialRep>& initial_temp,
    const common::TemperaturePoint<FinalRep>& final_temp);
```

## What It Does

A gas heated under a free piston expands and does work. The heat is {math}`Q = m c_p \Delta T`, the stored energy {math}`\Delta U = m c_v \Delta T`, and the work is the difference, {math}`W = m (c_p - c_v)\Delta T = m R_s \Delta T`. The first heat capacity is the one at constant pressure.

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

`cp`, `cv`
: The specific heats at constant pressure and at constant volume, in that order; `cp` is the larger.

`initial_temp`, `final_temp`
: The temperatures, positive in kelvin.

`MassRep`, `CpRep`, `CvRep`, `InitialRep`, `FinalRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `thermo::IdealPath`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the heat capacities do not give a heat ratio above one (for example in the wrong order), or the mass or a temperature is not finite and positive.

## Practical Examples

### Example 1

One kilogram of air from 300 K to 400 K at constant pressure: `100 466.62` J of heat, `71 761.87` J stored, `28 704.75` J of work.

<!-- example: natsci/reference/ideal_gas/iso_p_1.cpp -->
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
  const auto p = thermo::iso_p(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(400.0));
  out.writeln("heat =", p.heat.si_value(), " J, work =", p.work.si_value(), " J, change in U =", p.delta_u.si_value(), " J");
}
```

Output

```text
heat = 100466.62  J, work = 28704.75  J, change in U = 71761.87  J
```
<!-- /example -->

### Example 2

The work is `m Rs dT`, the gas constant times the temperature change, whatever the heat capacities.

<!-- example: natsci/reference/ideal_gas/iso_p_2.cpp -->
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
  const auto p = thermo::iso_p(ScalarQuantity<common::Mass>::from_si(3.0), ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(450.0));
  out.writeln("work =", p.work.si_value(), " J;  m Rs dT =", 3.0 * 287.0475 * 150.0, " J");
}
```

Output

```text
work = 129171.375  J;  m Rs dT = 129171.375  J
```
<!-- /example -->

### Example 3

Lanes: a gas cooled (negative heat, negative work: the surroundings compress it), warmed a little, and warmed a lot.

<!-- example: natsci/reference/ideal_gas/iso_p_3.cpp -->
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
  const auto p = thermo::iso_p(SeriesQuantity<common::Mass>::from_si(pluss::make_series({1.0, 1.0, 1.0})), SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({1004.6662, 1004.6662, 1004.6662})), SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({717.6187, 717.6187, 717.6187})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({250.0, 310.0, 500.0})));
  out.writeln("heat (J) =", p.heat.si_value().items<double>());
  out.writeln("work (J) =", p.work.si_value().items<double>());
}
```

Output

```text
heat (J) = [-50233.31, 10046.66, 200933.24]
work (J) = [-14352.38, 2870.48, 57409.50]
```
<!-- /example -->

### Example 4

Passing `cv` first and `cp` second makes the heat ratio less than one, and is rejected.

<!-- example: natsci/reference/ideal_gas/iso_p_4.cpp -->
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
    thermo::iso_p(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(400.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::heat_ratio: cp - cv must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::iso_v`](iso_v.md), [`thermo::iso_t`](iso_t.md) and [`thermo::iso_s`](iso_s.md) are the other elementary paths.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="iso_v.html">
    <span class="label">Previous</span>
    <span class="title">iso_v</span>
  </a>
  <a class="next-link" href="iso_t.html">
    <span class="label">Next</span>
    <span class="title">iso_t</span>
  </a>
</div>
<!-- apiref:nav:end -->
