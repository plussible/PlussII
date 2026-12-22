# `thermo::iso_s`

[Back to The ideal gas](../ideal_gas.md)

Heat, work and stored energy for an adiabatic change of volume.

## Signature

```cpp
template <QuantityRep MassRep, QuantityRep HeatRep, QuantityRep RatioRep, QuantityRep TemperatureRep, QuantityRep InitialVolumeRep, QuantityRep FinalVolumeRep>
auto thermo::iso_s(
    const common::Quantity<common::Mass, MassRep>& mass,
    const common::Quantity<thermo::SpecificHeat, HeatRep>& cv,
    const common::Quantity<common::Dimensionless, RatioRep>& gamma,
    const common::TemperaturePoint<TemperatureRep>& initial_temp,
    const common::Quantity<common::Volume, InitialVolumeRep>& initial_volume,
    const common::Quantity<common::Volume, FinalVolumeRep>& final_volume);
```

## What It Does

With no heat flow the temperature follows the volume as {math}`T_2 = T_1 (V_1/V_2)^{\gamma - 1}`; the work delivered is the energy lost, {math}`W = -m c_v (T_2 - T_1)`, and the heat is zero. Expansion cools the gas, compression warms it.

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

`gamma`
: The heat ratio; above one.

`initial_temp`
: The temperature at the start, positive in kelvin.

`initial_volume`, `final_volume`
: The volumes at the start and the end; positive.

`MassRep`, `HeatRep`, `RatioRep`, `TemperatureRep`, `InitialVolumeRep`, `FinalVolumeRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `thermo::IdealPath`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the mass or `cv` is not positive, the heat ratio is not above one, the temperature or a volume is not finite and positive.

## Practical Examples

### Example 1

One kilogram of air expanding to four times its volume from 300 K: it cools to `172.30` K and delivers `91 636.50` J, with no heat.

<!-- example: natsci/reference/ideal_gas/iso_s_1.cpp -->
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
  const auto p = thermo::iso_s(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), ScalarQuantity<common::Dimensionless>::from_si(1.4), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.2), ScalarQuantity<common::Volume>::from_si(0.8));
  out.writeln("final T =", p.final_temp.si_value(), " K, work =", p.work.si_value(), " J, heat =", p.heat.si_value(), " J, change in U =", p.delta_u.si_value(), " J");
}
```

Output

```text
final T = 172.30  K, work = 91636.50  J, heat = 0.00  J, change in U = -91636.50  J
```
<!-- /example -->

### Example 2

Compression to a quarter of the volume heats the gas. The invariant `T V^(gamma - 1)` is the same before and after.

<!-- example: natsci/reference/ideal_gas/iso_s_2.cpp -->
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
  const auto p = thermo::iso_s(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), ScalarQuantity<common::Dimensionless>::from_si(1.4), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.8), ScalarQuantity<common::Volume>::from_si(0.2));
  out.writeln("final T =", p.final_temp.si_value(), " K, work =", p.work.si_value(), " J;  T V^0.4 before =", 300.0 * std::pow(0.8, 0.4), ", after =", p.final_temp.si_value() * std::pow(0.2, 0.4));
}
```

Output

```text
final T = 522.330  K, work = -159548.408  J;  T V^0.4 before = 274.383 , after = 274.383
```
<!-- /example -->

### Example 3

Lanes: three heat ratios, a monatomic gas cools most and a gas with many degrees of freedom the least, when expanded to double the volume.

<!-- example: natsci/reference/ideal_gas/iso_s_3.cpp -->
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
  const auto cv = SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({717.6187, 717.6187, 717.6187}));
  const auto p = thermo::iso_s(SeriesQuantity<common::Mass>::from_si(pluss::make_series({1.0, 1.0, 1.0})), cv, SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.667, 1.4, 1.2})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.1, 0.1, 0.1})), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.2, 0.2, 0.2})));
  out.writeln("final T (K) =", p.final_temp.si_value().items<double>());
}
```

Output

```text
final T (K) = [188.94, 227.36, 261.17]
```
<!-- /example -->

### Example 4

A heat ratio of one is rejected.

<!-- example: natsci/reference/ideal_gas/iso_s_4.cpp -->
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
    thermo::iso_s(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.0), ScalarQuantity<common::Dimensionless>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.1), ScalarQuantity<common::Volume>::from_si(0.2));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::iso_s: heat ratio must be finite and greater than one
```
<!-- /example -->

## See Also

- [`thermo::pv_work`](pv_work.md) integrates the work along `p V^gamma` = const numerically.
- [`thermo::iso_v`](iso_v.md), [`thermo::iso_p`](iso_p.md) and [`thermo::iso_t`](iso_t.md) are the other elementary paths.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="iso_t.html">
    <span class="label">Previous</span>
    <span class="title">iso_t</span>
  </a>
</div>
<!-- apiref:nav:end -->
