# `astro::mean_rate`

[Back to Orbits](../orbits.md)

The mean motion of an orbit.

## Signature

```cpp
template <QuantityRep Rep>
common::SeriesQuantity<common::Frequency> astro::mean_rate(
    const astro::Elements& elements,
    const common::Quantity<astro::GravParam, Rep>& mu);
```

## What It Does

The mean motion {math}`n = \sqrt{\mu/|a|^3}`, in radians per second: the rate at which the mean anomaly grows. For an ellipse it is {math}`2\pi/T`. It is also defined for hyperbolas, using the magnitude of the negative axis, so that [`astro::advance`](advance.md) can move them forward.

## Parameters

`elements`
: The orbital elements.

`mu`
: The gravitational parameter in m^3/s^2.

## Returns

A `SeriesQuantity<Frequency>`, in rad/s.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when `mu` is not positive and finite.

## Practical Examples

### Example 1

At `7000` km: `0.001078` rad/s, so `2 pi / n` is the period.

<!-- example: natsci/reference/orbits/mean_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto e = astro::make_elem(length(pluss::make_series({7.0e6})), number(pluss::make_series({0.1})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  const auto n = astro::mean_rate(e, mu).si_value();
  out.writeln("n (rad/s) =", flat(n), " 2 pi / n (s) =", flat(n.reciprocal().mul(2.0 * std::numbers::pi)), " period (s) =", flat(astro::period(e, mu).si_value()));
}
```

Output

```text
n (rad/s) = [0.001078]  2 pi / n (s) = [5828.516638]  period (s) = [5828.516638]
```
<!-- /example -->

### Example 2

A hyperbola uses the magnitude of the axis: `a = -2e7` gives the same rate as `a = 2e7`.

<!-- example: natsci/reference/orbits/mean_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(9));
  const auto h = astro::make_elem(length(pluss::make_series({-2.0e7})), number(pluss::make_series({1.5})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  const auto e = astro::make_elem(length(pluss::make_series({2.0e7})), number(pluss::make_series({0.5})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  out.writeln("hyperbola:", flat(astro::mean_rate(h, mu).si_value()), " ellipse:", flat(astro::mean_rate(e, mu).si_value()));
}
```

Output

```text
hyperbola: [0.000223215]  ellipse: [0.000223215]
```
<!-- /example -->

### Example 3

The rate falls with the axis to the power `-3/2`: doubling the axis divides it by `2^1.5`.

<!-- example: natsci/reference/orbits/mean_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto e = astro::make_elem(length(pluss::make_series({7.0e6, 1.4e7})), number(pluss::make_series({0.1, 0.1})), number(pluss::make_series({0.0, 0.0})), number(pluss::make_series({0.0, 0.0})), number(pluss::make_series({0.0, 0.0})), number(pluss::make_series({0.0, 0.0})));
  const auto n = astro::mean_rate(e, mu).si_value().items<double>();
  out.writeln("ratio of the rates =", n[0] / n[1], " 2^1.5 =", std::pow(2.0, 1.5));
}
```

Output

```text
ratio of the rates = 2.828427  2^1.5 = 2.828427
```
<!-- /example -->

## See Also

- [`astro::period`](period.md) is the period of an ellipse.
- [`astro::to_mean`](to_mean.md) and [`astro::solve_mean`](solve_mean.md) use the mean anomaly.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="period.html">
    <span class="label">Previous</span>
    <span class="title">period</span>
  </a>
  <a class="next-link" href="to_mean.html">
    <span class="label">Next</span>
    <span class="title">to_mean</span>
  </a>
</div>
<!-- apiref:nav:end -->
