# `thermo::heat_ratio`

[Back to The ideal gas](../ideal_gas.md)

The heat ratio from the two specific heats.

## Signature

```cpp
template <QuantityRep CpRep, QuantityRep CvRep>
auto thermo::heat_ratio(
    const common::Quantity<thermo::SpecificHeat, CpRep>& cp,
    const common::Quantity<thermo::SpecificHeat, CvRep>& cv);
```

## What It Does

The ratio {math}`\gamma = c_p/c_v` of the heat capacity at constant pressure to the one at constant volume. For an ideal gas {math}`c_p` exceeds {math}`c_v`, so the ratio is above one and the call raises an error otherwise.

## Parameters

`cp`, `cv`
: The two specific heats in J/(kg K), both positive with `cp` larger than `cv`.

`CpRep`, `CvRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<Dimensionless>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when a heat capacity is not positive or `cp` does not exceed `cv`.

## Practical Examples

### Example 1

Air from its measured heat capacities: `1.4`.

<!-- example: natsci/reference/ideal_gas/heat_ratio_1.cpp -->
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
  const auto g = thermo::heat_ratio(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187));
  out.writeln("gamma =", g.si_value());
}
```

Output

```text
gamma = 1.4000
```
<!-- /example -->

### Example 2

Lanes: three gases in one call. The heat ratio falls as the molecule gets more complicated: argon, nitrogen, carbon dioxide.

<!-- example: natsci/reference/ideal_gas/heat_ratio_2.cpp -->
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
  const auto g = thermo::heat_ratio(SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({520.3, 1039.0, 846.0})), SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({312.2, 742.0, 657.0})));
  out.writeln("gamma =", g.si_value().items<double>());
}
```

Output

```text
gamma = [1.6666, 1.4003, 1.2877]
```
<!-- /example -->

### Example 3

`cp` and `cv` of a gas with `Rs = 287`, `gamma = 1.4` give back the ratio, to rounding.

<!-- example: natsci/reference/ideal_gas/heat_ratio_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(2));
  const auto rs = ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0);
  const auto g = ScalarQuantity<common::Dimensionless>::from_si(1.4);
  out.writeln("error of the ratio =", thermo::heat_ratio(thermo::cp(rs, g), thermo::cv(rs, g)).si_value() - 1.4);
}
```

Output

```text
error of the ratio = 0.00e+00
```
<!-- /example -->

### Example 4

`cp` smaller than `cv` is rejected: no ideal gas has it.

<!-- example: natsci/reference/ideal_gas/heat_ratio_4.cpp -->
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
    thermo::heat_ratio(ScalarQuantity<thermo::SpecificHeat>::from_si(700.0), ScalarQuantity<thermo::SpecificHeat>::from_si(1000.0));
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

- [`thermo::cp`](cp.md) and [`thermo::cv`](cv.md) are its inverse.
- [`thermo::sound_speed`](sound_speed.md) uses the ratio.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cp.html">
    <span class="label">Previous</span>
    <span class="title">cp</span>
  </a>
  <a class="next-link" href="energy.html">
    <span class="label">Next</span>
    <span class="title">energy</span>
  </a>
</div>
<!-- apiref:nav:end -->
