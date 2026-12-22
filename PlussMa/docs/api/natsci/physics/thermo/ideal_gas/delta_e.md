# `thermo::delta_e`

[Back to The ideal gas](../ideal_gas.md)

The change in stored energy from the heat received and the work delivered.

## Signature

```cpp
template <QuantityRep HeatRep, QuantityRep WorkRep>
auto thermo::delta_e(
    const common::Quantity<common::Energy, HeatRep>& heat,
    const common::Quantity<common::Energy, WorkRep>& work);
```

## What It Does

The first law of thermodynamics solved for the stored energy: {math}`\Delta U = Q - W`, with `heat` the heat received and `work` the work the gas delivers to its surroundings. The three functions `delta_e`, [`thermo::heat_in`](heat_in.md) and [`thermo::work_out`](work_out.md) solve it for each of its three terms.

## Parameters

`heat`
: The heat the gas receives (negative if it gives heat up).

`work`
: The work the gas delivers (negative if work is done on it).

`HeatRep`, `WorkRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<Energy>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the heat or the work is not finite.

## Practical Examples

### Example 1

A gas takes in 500 J of heat and does 200 J of work: it stores 300 J.

<!-- example: natsci/reference/ideal_gas/delta_e_1.cpp -->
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
  out.writeln("change in stored energy =", thermo::delta_e(ScalarQuantity<common::Energy>::from_si(500.0), ScalarQuantity<common::Energy>::from_si(200.0)).si_value(), " J");
}
```

Output

```text
change in stored energy = 300.0  J
```
<!-- /example -->

### Example 2

Compression: work is done on the gas (negative work out) while it gives up 50 J of heat.

<!-- example: natsci/reference/ideal_gas/delta_e_2.cpp -->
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
  out.writeln("change in stored energy =", thermo::delta_e(ScalarQuantity<common::Energy>::from_si(-50.0), ScalarQuantity<common::Energy>::from_si(-400.0)).si_value(), " J");
}
```

Output

```text
change in stored energy = 350.0  J
```
<!-- /example -->

### Example 3

Lanes: three processes at once.

<!-- example: natsci/reference/ideal_gas/delta_e_3.cpp -->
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
  const auto du = thermo::delta_e(SeriesQuantity<common::Energy>::from_si(pluss::make_series({100.0, 250.0, 0.0})), SeriesQuantity<common::Energy>::from_si(pluss::make_series({100.0, 50.0, 75.0})));
  out.writeln("change in stored energy (J) =", du.si_value().items<double>());
}
```

Output

```text
change in stored energy (J) = [0.0, 200.0, -75.0]
```
<!-- /example -->

### Example 4

A work that is not finite is rejected.

<!-- example: natsci/reference/ideal_gas/delta_e_4.cpp -->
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
    thermo::delta_e(ScalarQuantity<common::Energy>::from_si(100.0), ScalarQuantity<common::Energy>::from_si(std::nan("")));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::delta_e: work output must be finite
```
<!-- /example -->

## See Also

- [`thermo::heat_in`](heat_in.md) and [`thermo::work_out`](work_out.md) solve the same law for the other terms.
- [`thermo::iso_p`](iso_p.md) and the other path functions return all three terms together.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="beta.html">
    <span class="label">Previous</span>
    <span class="title">beta</span>
  </a>
  <a class="next-link" href="heat_in.html">
    <span class="label">Next</span>
    <span class="title">heat_in</span>
  </a>
</div>
<!-- apiref:nav:end -->
