# `astro::peri`

[Back to Orbits](../orbits.md)

The closest distance of an orbit to the central body.

## Signature

```cpp
common::SeriesQuantity<common::Length> astro::peri(
    const astro::Elements& elements);
```

## What It Does

The periapsis distance {math}`r_p = a(1 - e)` from the centre of the attracting body. It is defined for ellipses and for hyperbolas (where the negative axis makes `a (1 - e)` the positive closest approach).

## Parameters

`elements`
: The orbital elements.

## Returns

A `SeriesQuantity<Length>`.

## Errors

None are raised.

## Practical Examples

### Example 1

`a = 10 000` km and `e = 0.3`: `7000` km.

<!-- example: natsci/reference/orbits/peri_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto e = astro::make_elem(length(pluss::make_series({1.0e7})), number(pluss::make_series({0.3})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  out.writeln("periapsis (km) =", flat(astro::peri(e).si_value().div(1000.0)));
}
```

Output

```text
periapsis (km) = [7000.000]
```
<!-- /example -->

### Example 2

A hyperbolic orbit, `a = -20 000` km and `e = 1.5`: the closest approach is `a (1 - e) = 10 000` km.

<!-- example: natsci/reference/orbits/peri_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto e = astro::make_elem(length(pluss::make_series({-2.0e7})), number(pluss::make_series({1.5})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  out.writeln("periapsis (km) =", flat(astro::peri(e).si_value().div(1000.0)));
}
```

Output

```text
periapsis (km) = [10000.000]
```
<!-- /example -->

### Example 3

It equals the position length at the moment of periapsis passage: a state built at `nu = 0` is at the periapsis distance.

<!-- example: natsci/reference/orbits/peri_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto e = astro::make_elem(length(pluss::make_series({1.2e7})), number(pluss::make_series({0.4})), number(pluss::make_series({0.6})), number(pluss::make_series({1.0})), number(pluss::make_series({2.0})), number(pluss::make_series({0.0})));
  out.writeln("periapsis (km) =", flat(astro::peri(e).si_value().div(1000.0)), " distance at nu = 0 (km) =", flat(astro::from_elem(e, mu).position().si_value().norm(2.0, -1, false).div(1000.0)));
}
```

Output

```text
periapsis (km) = [7200.0000]  distance at nu = 0 (km) = [7200.0000]
```
<!-- /example -->

## See Also

- [`astro::apo`](apo.md) is the farthest distance.
- [`astro::period`](period.md) is the period.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ecc_vec.html">
    <span class="label">Previous</span>
    <span class="title">ecc_vec</span>
  </a>
  <a class="next-link" href="apo.html">
    <span class="label">Next</span>
    <span class="title">apo</span>
  </a>
</div>
<!-- apiref:nav:end -->
