# `astro::apo`

[Back to Orbits](../orbits.md)

The farthest distance of an elliptic orbit from the central body.

## Signature

```cpp
common::SeriesQuantity<common::Length> astro::apo(
    const astro::Elements& elements);
```

## What It Does

The apoapsis distance {math}`r_a = a(1 + e)`. Only closed orbits have one, so a hyperbola is rejected.

## Parameters

`elements`
: The orbital elements; every orbit must be elliptic.

## Returns

A `SeriesQuantity<Length>`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when an orbit is not elliptic.

## Practical Examples

### Example 1

`a = 10 000` km and `e = 0.3`: `13 000` km.

<!-- example: natsci/reference/orbits/apo_1.cpp -->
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
  out.writeln("apoapsis (km) =", flat(astro::apo(e).si_value().div(1000.0)));
}
```

Output

```text
apoapsis (km) = [13000.000]
```
<!-- /example -->

### Example 2

The two extremes add to the major axis: lanes of three eccentricities.

<!-- example: natsci/reference/orbits/apo_2.cpp -->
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
  const auto e = astro::make_elem(length(pluss::make_series({1.0e7, 1.0e7, 1.0e7})), number(pluss::make_series({0.0, 0.5, 0.9})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})));
  out.writeln("peri + apo (km) =", astro::peri(e).si_value().add(astro::apo(e).si_value()).div(1000.0).items<double>(), " 2 a = 20000");
}
```

Output

```text
peri + apo (km) = [20000.000, 20000.000, 20000.000]  2 a = 20000
```
<!-- /example -->

### Example 3

The farthest point of an orbit from a state: the state advanced to half a period is at the apoapsis distance.

<!-- example: natsci/reference/orbits/apo_3.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({6.578e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 10.2e3, 0.0})));
  const auto e = astro::to_elem(s, mu);
  const double half = flat(astro::period(e, mu).si_value())[0] / 2.0;
  const auto later = astro::advance(s, ScalarQuantity<common::Time>::from_si(half), mu).state;
  out.writeln("apoapsis (km) =", flat(astro::apo(e).si_value().div(1000.0)), " distance at half a period (km) =", flat(later.position().si_value().norm(2.0, -1, false).div(1000.0)));
}
```

Output

```text
apoapsis (km) = [39900.6344]  distance at half a period (km) = [39900.6344]
```
<!-- /example -->

### Example 4

A hyperbola has no apoapsis.

<!-- example: natsci/reference/orbits/apo_4.cpp -->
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
  const auto e = astro::make_elem(length(pluss::make_series({-2.0e7})), number(pluss::make_series({1.5})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  try {
    astro::apo(e);
  } catch (const pluss::Error &err) {
    out.writeln(err.message());
  }
}
```

Output

```text
natsci::astro::apo: every orbit must be elliptic
```
<!-- /example -->

## See Also

- [`astro::peri`](peri.md) is the closest distance.
- [`astro::period`](period.md) is the period.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="peri.html">
    <span class="label">Previous</span>
    <span class="title">peri</span>
  </a>
  <a class="next-link" href="period.html">
    <span class="label">Next</span>
    <span class="title">period</span>
  </a>
</div>
<!-- apiref:nav:end -->
