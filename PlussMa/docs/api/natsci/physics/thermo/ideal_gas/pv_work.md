# `thermo::pv_work`

[Back to The ideal gas](../ideal_gas.md)

The work done by a gas along a pressure law, from the area under the pressure curve.

## Signature

```cpp
template <typename PressureFn>
auto thermo::pv_work(
    PressureFn pressure_fn,
    common::ScalarQuantity<common::Volume> initial_volume,
    common::ScalarQuantity<common::Volume> final_volume,
    const pluss::subsp::math::integ::QuadraOptions& options = {});
```

## What It Does

The work the gas delivers while its volume changes from `initial_volume` to `final_volume`, {math}`W = \int p\,\mathrm{d}V`, integrated numerically. Use it for a path that none of the elementary ones describes: `pressure_fn` takes a `SeriesQuantity<Volume>` and returns a `SeriesQuantity<Pressure>` of the same shape. The result reports the value with the error estimate of the integration; see [`QuadraOptions`](../../../../numerics/integ/QuadraOptions.md) for its fields.

`common::QuadResult<Energy>` with fields:

| Field | Type | Meaning |
|---|---|---|
| `value` | `SeriesQuantity<Energy>` | The work, a one-element series. |
| `error` | `double` | The estimated integration error. |
| `evaluations` | `std::int64_t` | The number of pressure evaluations. |
| `refinements` | `std::int64_t` | The number of refinements of the grid. |
| `converged` | `bool` | True when the error estimate met the tolerance. |
| `rule` | `QuadraRule` | The rule that produced the value. |

## Parameters

`pressure_fn`
: The pressure as a function of volume.

`initial_volume`, `final_volume`
: The end volumes; both positive. The work is negative when the gas is compressed.

`options`
: The quadrature options; the defaults are the Simpson rule with refinement to a tolerance of `1e-10`.

`PressureFn`
: The type of `pressure_fn`: any callable that takes a `SeriesQuantity<Volume>` and returns a `SeriesQuantity<Pressure>` of the same shape.

## Returns

A `common::QuadResult<Energy>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when a volume is not finite and positive.

## Practical Examples

### Example 1

The isothermal path `p = nRT/V`: the integral agrees with the closed form `nRT ln(V2/V1)`.

<!-- example: natsci/reference/ideal_gas/pv_work_1.cpp -->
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
  const auto n = SeriesQuantity<common::Amount>::from_si(pluss::series::make(1.0));
  const auto t = TemperaturePoint<>::from_si(300.0);
  const auto w = thermo::pv_work([&](const SeriesQuantity<common::Volume> &v) { return thermo::pressure(n, t, v); }, ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.04));
  out.writeln("work =", w.value.si_value().item<double>(), " J, closed form", 8.31446261815324 * 300.0 * std::log(4.0), " J, converged =", w.converged ? "yes" : "no");
}
```

Output

```text
work = 3457.8878  J, closed form 3457.8878  J, converged = yes
```
<!-- /example -->

### Example 2

A constant pressure, an isobaric path: the work is `p dV`. The function must return a pressure for every volume it is given, so it is built from the volume.

<!-- example: natsci/reference/ideal_gas/pv_work_2.cpp -->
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
  const auto w = thermo::pv_work([](const SeriesQuantity<common::Volume> &v) { return SeriesQuantity<common::Pressure>::from_si(v.si_value().mul(0.0).add(2.0e5)); }, ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.025));
  out.writeln("work =", w.value.si_value().item<double>(), " J;  p dV =", 2.0e5 * 0.015, " J");
}
```

Output

```text
work = 3000.000  J;  p dV = 3000.000  J
```
<!-- /example -->

### Example 3

An adiabatic path `p = p1 (V1/V)^gamma`, here a compression to a quarter of the volume, with the Gauss-Legendre rule: the work is `(p1 V1 - p2 V2)/(gamma - 1)`, negative because the surroundings do the work.

<!-- example: natsci/reference/ideal_gas/pv_work_3.cpp -->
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
  pluss::subsp::math::integ::QuadraOptions opt;
  opt.rule = pluss::subsp::math::integ::QuadraRule::GaussLegendre;
  const double g = 1.4, p1 = 1.0e5, v1 = 0.02, v2 = 0.005;
  const auto w = thermo::pv_work([&](const SeriesQuantity<common::Volume> &v) { return SeriesQuantity<common::Pressure>::from_si(v.si_value().reciprocal().mul(v1).pow(g).mul(p1)); }, ScalarQuantity<common::Volume>::from_si(v1), ScalarQuantity<common::Volume>::from_si(v2), opt);
  const double p2 = p1 * std::pow(v1 / v2, g);
  out.writeln("work by quadrature =", w.value.si_value().item<double>(), " J;  closed form (p1 V1 - p2 V2)/(gamma - 1) =", (p1 * v1 - p2 * v2) / (g - 1.0), " J");
}
```

Output

```text
work by quadrature = -3705.506  J;  closed form (p1 V1 - p2 V2)/(gamma - 1) = -3705.506  J
```
<!-- /example -->

### Example 4

An initial volume of zero is rejected.

<!-- example: natsci/reference/ideal_gas/pv_work_4.cpp -->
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
    thermo::pv_work([](const SeriesQuantity<common::Volume> &v) { return SeriesQuantity<common::Pressure>::from_si(v.si_value()); }, ScalarQuantity<common::Volume>::from_si(0.0), ScalarQuantity<common::Volume>::from_si(1.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::pv_work: initial volume must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::iso_t`](iso_t.md) and [`thermo::iso_s`](iso_s.md) are closed forms of two common paths.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="work_out.html">
    <span class="label">Previous</span>
    <span class="title">work_out</span>
  </a>
  <a class="next-link" href="iso_v.html">
    <span class="label">Next</span>
    <span class="title">iso_v</span>
  </a>
</div>
<!-- apiref:nav:end -->
