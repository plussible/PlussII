# `thermo::iso_t`

[Back to The ideal gas](../ideal_gas.md)

Heat, work and stored energy for an isothermal change of volume.

## Signature

```cpp
template <QuantityRep AmountRep, QuantityRep TemperatureRep, QuantityRep InitialVolumeRep, QuantityRep FinalVolumeRep>
auto thermo::iso_t(
    const common::Quantity<common::Amount, AmountRep>& amount,
    const common::TemperaturePoint<TemperatureRep>& temperature,
    const common::Quantity<common::Volume, InitialVolumeRep>& initial_volume,
    const common::Quantity<common::Volume, FinalVolumeRep>& final_volume);
```

## What It Does

At constant temperature the stored energy of an ideal gas does not change, so the heat taken in is the work delivered: {math}`Q = W = nRT\ln(V_2/V_1)`. Expansion gives positive work, compression negative.

`thermo::IdealPath` with fields:

| Field | Type | Meaning |
|---|---|---|
| `final_temp` | `TemperaturePoint` | The temperature at the end of the path. |
| `work` | `Quantity<Energy>` | The work the gas delivers to its surroundings. |
| `heat` | `Quantity<Energy>` | The heat the gas receives. |
| `delta_u` | `Quantity<Energy>` | The change in the energy the gas stores, `heat - work`. |

## Parameters

`amount`
: The amount of gas in moles; positive.

`temperature`
: The constant temperature, positive in kelvin.

`initial_volume`, `final_volume`
: The volumes at the start and the end; positive.

`AmountRep`, `TemperatureRep`, `InitialVolumeRep`, `FinalVolumeRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `thermo::IdealPath`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the amount, the temperature or a volume is not finite and positive.

## Practical Examples

### Example 1

One mole expanding to four times its volume at 300 K: `3457.89` J in as heat, the same out as work.

<!-- example: natsci/reference/ideal_gas/iso_t_1.cpp -->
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
  const auto p = thermo::iso_t(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.04));
  out.writeln("work =", p.work.si_value(), " J, heat =", p.heat.si_value(), " J, change in U =", p.delta_u.si_value(), " J;  nRT ln 4 =", 8.31446261815324 * 300.0 * std::log(4.0), " J");
}
```

Output

```text
work = 3457.89  J, heat = 3457.89  J, change in U = 0.00  J;  nRT ln 4 = 3457.89  J
```
<!-- /example -->

### Example 2

Compression to a quarter of the volume: the work is the negative of the expansion work.

<!-- example: natsci/reference/ideal_gas/iso_t_2.cpp -->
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
  const auto up = thermo::iso_t(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.04));
  const auto down = thermo::iso_t(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.04), ScalarQuantity<common::Volume>::from_si(0.01));
  out.writeln("expansion work =", up.work.si_value(), " J, compression work =", down.work.si_value(), " J");
}
```

Output

```text
expansion work = 3457.89  J, compression work = -3457.89  J
```
<!-- /example -->

### Example 3

Lanes: the work against the volume ratio. Doubling the ratio adds the same amount of work each time, because the work follows the logarithm of the ratio.

<!-- example: natsci/reference/ideal_gas/iso_t_3.cpp -->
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
  const auto v1 = SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.01, 0.01, 0.01, 0.01}));
  const auto v2 = SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.02, 0.04, 0.08, 0.16}));
  const auto p = thermo::iso_t(SeriesQuantity<common::Amount>::from_si(pluss::make_series({1.0, 1.0, 1.0, 1.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0, 300.0})), v1, v2);
  out.writeln("work (J) =", p.work.si_value().items<double>(), " nRT ln 2 =", 8.31446261815324 * 300.0 * std::log(2.0));
}
```

Output

```text
work (J) = [1728.94, 3457.89, 5186.83, 6915.78]  nRT ln 2 = 1728.94
```
<!-- /example -->

### Example 4

A final volume of zero is rejected.

<!-- example: natsci/reference/ideal_gas/iso_t_4.cpp -->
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
    thermo::iso_t(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::iso_t: final volume must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::pv_work`](pv_work.md) integrates the same work numerically.
- [`thermo::iso_v`](iso_v.md), [`thermo::iso_p`](iso_p.md) and [`thermo::iso_s`](iso_s.md) are the other elementary paths.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="iso_p.html">
    <span class="label">Previous</span>
    <span class="title">iso_p</span>
  </a>
  <a class="next-link" href="iso_s.html">
    <span class="label">Next</span>
    <span class="title">iso_s</span>
  </a>
</div>
<!-- apiref:nav:end -->
