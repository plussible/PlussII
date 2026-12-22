# `thermo::cv`

[Back to The ideal gas](../ideal_gas.md)

The specific heat at constant volume of a calorically perfect gas.

## Signature

```cpp
template <QuantityRep GasRep, QuantityRep RatioRep>
auto thermo::cv(
    const common::Quantity<thermo::SpecificGasConstant, GasRep>& gas_constant,
    const common::Quantity<common::Dimensionless, RatioRep>& gamma);
```

## What It Does

For a gas with constant heat ratio {math}`\gamma = c_p/c_v`, the heat capacity at constant volume is

```{math}
c_v = \frac{R_s}{\gamma - 1}.
```

It is the energy needed to warm one kilogram by one kelvin without letting it expand.

## Parameters

`gas_constant`
: The specific gas constant; positive.

`gamma`
: The heat ratio; above one (1.4 for a diatomic gas, 5/3 for a monatomic one).

`GasRep`, `RatioRep`
: The numeric representation of the matching quantity, a host scalar or a `pluss::Series`; each is deduced from the argument, so one call takes either.

## Returns

A `Quantity<SpecificHeat>`, in J/(kg K).

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when the gas constant is not positive or the heat ratio is not above one.

## Practical Examples

### Example 1

Air with `gamma = 1.4`: `cv` is 2.5 times the gas constant.

<!-- example: natsci/reference/ideal_gas/cv_1.cpp -->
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
  const auto cv = thermo::cv(ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475), ScalarQuantity<common::Dimensionless>::from_si(1.4));
  out.writeln("cv =", cv.si_value(), " J/(kg K);  Rs / 0.4 =", 287.0475 / 0.4);
}
```

Output

```text
cv = 717.6188  J/(kg K);  Rs / 0.4 = 717.6187
```
<!-- /example -->

### Example 2

A monatomic gas, `gamma = 5/3`: `cv` is 1.5 times the gas constant. Helium, `0.0040026` kg/mol.

<!-- example: natsci/reference/ideal_gas/cv_2.cpp -->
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
  const auto rs = thermo::gas_const(ScalarQuantity<thermo::MolarMass>::from_si(0.0040026));
  const auto cv = thermo::cv(rs, ScalarQuantity<common::Dimensionless>::from_si(5.0 / 3.0));
  out.writeln("Rs =", rs.si_value(), " cv =", cv.si_value(), " cv / Rs =", cv.si_value() / rs.si_value());
}
```

Output

```text
Rs = 2077.2654  cv = 3115.8981  cv / Rs = 1.5000
```
<!-- /example -->

### Example 3

Lanes: `cv` falls as the heat ratio rises, for `gamma` from 1.1 to 1.67.

<!-- example: natsci/reference/ideal_gas/cv_3.cpp -->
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
  const auto g = pluss::make_series({1.1, 1.2, 1.4, 1.67});
  const auto cv = thermo::cv(SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0, 287.0, 287.0, 287.0})), SeriesQuantity<common::Dimensionless>::from_si(g)).si_value();
  out.writeln("cv (J/(kg K)) =", cv.items<double>(), " cv (gamma - 1) / Rs =", cv.mul(g.sub(1.0)).div(287.0).items<double>());
}
```

Output

```text
cv (J/(kg K)) = [2870.0000, 1435.0000, 717.5000, 428.3582]  cv (gamma - 1) / Rs = [1.0000, 1.0000, 1.0000, 1.0000]
```
<!-- /example -->

### Example 4

A heat ratio of one, which would make the heat capacity infinite, is rejected.

<!-- example: natsci/reference/ideal_gas/cv_4.cpp -->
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
    thermo::cv(ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0), ScalarQuantity<common::Dimensionless>::from_si(1.0));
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

- [`thermo::cp`](cp.md) adds the gas constant.
- [`thermo::heat_ratio`](heat_ratio.md) goes the other way.
- [`thermo::energy`](energy.md) uses it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="density.html">
    <span class="label">Previous</span>
    <span class="title">density</span>
  </a>
  <a class="next-link" href="cp.html">
    <span class="label">Next</span>
    <span class="title">cp</span>
  </a>
</div>
<!-- apiref:nav:end -->
