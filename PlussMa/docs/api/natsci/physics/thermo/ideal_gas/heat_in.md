# `thermo::heat_in`

[Back to The ideal gas](../ideal_gas.md)

The heat needed for a given change in stored energy and work delivered.

## Signature

```cpp
template <QuantityRep EnergyRep, QuantityRep WorkRep>
auto thermo::heat_in(
    const common::Quantity<common::Energy, EnergyRep>& stored_change,
    const common::Quantity<common::Energy, WorkRep>& work);
```

## What It Does

The first law solved for the heat: {math}`Q = \Delta U + W`. It answers how much heat a process must be given to store a certain energy while delivering a certain work.

## Parameters

`stored_change`
: The change in the stored energy.

`work`
: The work delivered.

`EnergyRep`, `WorkRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<Energy>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when an argument is not finite.

## Practical Examples

### Example 1

To store 300 J while delivering 200 J of work the gas needs 500 J of heat.

<!-- example: natsci/reference/ideal_gas/heat_in_1.cpp -->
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
  out.writeln("heat =", thermo::heat_in(ScalarQuantity<common::Energy>::from_si(300.0), ScalarQuantity<common::Energy>::from_si(200.0)).si_value(), " J");
}
```

Output

```text
heat = 500.0  J
```
<!-- /example -->

### Example 2

A process that stores nothing (isothermal): the heat equals the work, `3457.89` J for one mole expanding by a factor of four at 300 K.

<!-- example: natsci/reference/ideal_gas/heat_in_2.cpp -->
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
  const auto path = thermo::iso_t(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.04));
  out.writeln("heat =", thermo::heat_in(path.delta_u, path.work).si_value(), " J, work =", path.work.si_value(), " J");
}
```

Output

```text
heat = 3457.89  J, work = 3457.89  J
```
<!-- /example -->

### Example 3

Lanes: three processes at once.

<!-- example: natsci/reference/ideal_gas/heat_in_3.cpp -->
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
  const auto q = thermo::heat_in(SeriesQuantity<common::Energy>::from_si(pluss::make_series({-10.0, 0.0, 40.0})), SeriesQuantity<common::Energy>::from_si(pluss::make_series({30.0, 30.0, 30.0})));
  out.writeln("heat (J) =", q.si_value().items<double>());
}
```

Output

```text
heat (J) = [20.0, 30.0, 70.0]
```
<!-- /example -->

### Example 4

An infinite stored energy is rejected.

<!-- example: natsci/reference/ideal_gas/heat_in_4.cpp -->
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
    thermo::heat_in(ScalarQuantity<common::Energy>::from_si(INFINITY), ScalarQuantity<common::Energy>::from_si(1.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::heat_in: stored-energy change must be finite
```
<!-- /example -->

## See Also

- [`thermo::delta_e`](delta_e.md) and [`thermo::work_out`](work_out.md) solve the same law for the other terms.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="delta_e.html">
    <span class="label">Previous</span>
    <span class="title">delta_e</span>
  </a>
  <a class="next-link" href="work_out.html">
    <span class="label">Next</span>
    <span class="title">work_out</span>
  </a>
</div>
<!-- apiref:nav:end -->
