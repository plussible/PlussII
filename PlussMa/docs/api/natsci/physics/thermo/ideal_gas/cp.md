# `thermo::cp`

[Back to The ideal gas](../ideal_gas.md)

The specific heat at constant pressure of a calorically perfect gas.

## Signature

```cpp
template <QuantityRep GasRep, QuantityRep RatioRep>
auto thermo::cp(
    const common::Quantity<thermo::SpecificGasConstant, GasRep>& gas_constant,
    const common::Quantity<common::Dimensionless, RatioRep>& gamma);
```

## What It Does

The heat capacity at constant pressure, {math}`c_p = c_v + R_s = \gamma R_s/(\gamma - 1)`. It is larger than {math}`c_v` by the work the gas does pushing its surroundings aside as it warms.

## Parameters

`gas_constant`
: The specific gas constant; positive.

`gamma`
: The heat ratio; above one.

`GasRep`, `RatioRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<SpecificHeat>`, in J/(kg K).

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) (from `thermo::cv`) when the gas constant is not positive or the heat ratio is not above one.

## Practical Examples

### Example 1

Air: `cp` is 3.5 times the gas constant for `gamma = 1.4`.

<!-- example: natsci/reference/ideal_gas/cp_1.cpp -->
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
  const auto cp = thermo::cp(ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475), ScalarQuantity<common::Dimensionless>::from_si(1.4));
  out.writeln("cp =", cp.si_value(), " J/(kg K);  3.5 Rs =", 3.5 * 287.0475);
}
```

Output

```text
cp = 1004.6663  J/(kg K);  3.5 Rs = 1004.6662
```
<!-- /example -->

### Example 2

The difference of the two capacities is the gas constant, for any heat ratio. Checked for three gases at once.

<!-- example: natsci/reference/ideal_gas/cp_2.cpp -->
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
  const auto rs = SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0, 2077.0, 188.9}));
  const auto g = SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.4, 1.667, 1.289}));
  const auto diff = thermo::cp(rs, g).si_value().sub(thermo::cv(rs, g).si_value());
  out.writeln("cp - cv =", diff.items<double>(), " Rs = 287.0, 2077.0, 188.9");
}
```

Output

```text
cp - cv = [287.0000, 2077.0000, 188.9000]  Rs = 287.0, 2077.0, 188.9
```
<!-- /example -->

### Example 3

The heat ratio recovered by `thermo::heat_ratio`.

<!-- example: natsci/reference/ideal_gas/cp_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto rs = ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0);
  const auto g = ScalarQuantity<common::Dimensionless>::from_si(1.35);
  out.writeln("recovered gamma =", thermo::heat_ratio(thermo::cp(rs, g), thermo::cv(rs, g)).si_value(), " started at 1.35");
}
```

Output

```text
recovered gamma = 1.350000  started at 1.35
```
<!-- /example -->

### Example 4

A heat ratio below one is rejected.

<!-- example: natsci/reference/ideal_gas/cp_4.cpp -->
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
    thermo::cp(ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0), ScalarQuantity<common::Dimensionless>::from_si(0.9));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::cv: heat ratio must be finite and greater than one
```
<!-- /example -->

## See Also

- [`thermo::cv`](cv.md) is the constant-volume capacity.
- [`thermo::heat_ratio`](heat_ratio.md) goes back to the ratio.
- [`thermo::enthalpy`](enthalpy.md) and [`thermo::iso_p`](iso_p.md) use it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cv.html">
    <span class="label">Previous</span>
    <span class="title">cv</span>
  </a>
  <a class="next-link" href="heat_ratio.html">
    <span class="label">Next</span>
    <span class="title">heat_ratio</span>
  </a>
</div>
<!-- apiref:nav:end -->
