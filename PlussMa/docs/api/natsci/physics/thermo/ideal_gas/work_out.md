# `thermo::work_out`

[Back to The ideal gas](../ideal_gas.md)

The work delivered from the heat received and the change in stored energy.

## Signature

```cpp
template <QuantityRep HeatRep, QuantityRep EnergyRep>
auto thermo::work_out(
    const common::Quantity<common::Energy, HeatRep>& heat,
    const common::Quantity<common::Energy, EnergyRep>& stored_change);
```

## What It Does

The first law solved for the work: {math}`W = Q - \Delta U`. A heat engine reads it as the heat taken in less the energy kept.

## Parameters

`heat`
: The heat received.

`stored_change`
: The change in the stored energy.

`HeatRep`, `EnergyRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<Energy>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when an argument is not finite.

## Practical Examples

### Example 1

500 J of heat in, 300 J stored: the gas delivers 200 J of work.

<!-- example: natsci/reference/ideal_gas/work_out_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  out.writeln("work =", thermo::work_out(ScalarQuantity<common::Energy>::from_si(500.0), ScalarQuantity<common::Energy>::from_si(300.0)).si_value(), " J");
}
```

Output

```text
work = 200.0  J
```
<!-- /example -->

### Example 2

At constant pressure the work is the heat minus the stored energy: the `Rs dT` of the gas, `28 704.75` J for a kilogram of air warmed 100 K.

<!-- example: natsci/reference/ideal_gas/work_out_2.cpp -->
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
  const auto path = thermo::iso_p(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(400.0));
  out.writeln("work =", thermo::work_out(path.heat, path.delta_u).si_value(), " J;  Rs dT =", 287.0475 * 100.0, " J");
}
```

Output

```text
work = 28704.75  J;  Rs dT = 28704.75  J
```
<!-- /example -->

### Example 3

Lanes: three engines at once.

<!-- example: natsci/reference/ideal_gas/work_out_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto w = thermo::work_out(SeriesQuantity<common::Energy>::from_si(pluss::make_series({1000.0, 1000.0, 1000.0})), SeriesQuantity<common::Energy>::from_si(pluss::make_series({700.0, 800.0, 1000.0})));
  out.writeln("work (J) =", w.si_value().items<double>());
}
```

Output

```text
work (J) = [300.0, 200.0, 0.0]
```
<!-- /example -->

### Example 4

A stored energy that is not finite is rejected.

<!-- example: natsci/reference/ideal_gas/work_out_4.cpp -->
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
    thermo::work_out(ScalarQuantity<common::Energy>::from_si(1.0), ScalarQuantity<common::Energy>::from_si(std::nan("")));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::work_out: stored-energy change must be finite
```
<!-- /example -->

## See Also

- [`thermo::delta_e`](delta_e.md) and [`thermo::heat_in`](heat_in.md) solve the same law for the other terms.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="heat_in.html">
    <span class="label">Previous</span>
    <span class="title">heat_in</span>
  </a>
  <a class="next-link" href="pv_work.html">
    <span class="label">Next</span>
    <span class="title">pv_work</span>
  </a>
</div>
<!-- apiref:nav:end -->
