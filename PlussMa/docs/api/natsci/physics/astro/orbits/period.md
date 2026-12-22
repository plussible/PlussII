# `astro::period`

[Back to Orbits](../orbits.md)

The orbital period of an elliptic orbit.

## Signature

```cpp
template <QuantityRep Rep>
common::SeriesQuantity<common::Time> astro::period(
    const astro::Elements& elements,
    const common::Quantity<astro::GravParam, Rep>& mu);
```

## What It Does

Kepler's third law, {math}`T = 2\pi\sqrt{a^3/\mu}`. The period depends on the semi-major axis only, not on the eccentricity.

## Parameters

`elements`
: The orbital elements; every orbit must be elliptic.

`mu`
: The gravitational parameter in m^3/s^2.

## Returns

A `SeriesQuantity<Time>`, in seconds.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when an orbit is not elliptic or `mu` is not positive and finite.

## Practical Examples

### Example 1

A low Earth orbit at `7000` km: about `97.2` minutes.

<!-- example: natsci/reference/orbits/period_1.cpp -->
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
  const auto e = astro::make_elem(length(pluss::make_series({7.0e6})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  out.writeln("period (min) =", flat(astro::period(e, mu).si_value().div(60.0)), " 2 pi sqrt(a^3 / mu) / 60 =", 2.0 * std::numbers::pi * std::sqrt(std::pow(7.0e6, 3.0) / 3.986004418e14) / 60.0);
}
```

Output

```text
period (min) = [97.1419]  2 pi sqrt(a^3 / mu) / 60 = 97.1419
```
<!-- /example -->

### Example 2

The geostationary orbit, `a = 42 164` km, has a period of one sidereal day, `86 164` seconds.

<!-- example: natsci/reference/orbits/period_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto e = astro::make_elem(length(pluss::make_series({4.2164e7})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  out.writeln("period (s) =", flat(astro::period(e, mu).si_value()));
}
```

Output

```text
period (s) = [86163.6]
```
<!-- /example -->

### Example 3

It does not depend on the eccentricity: three orbits with the same axis and `e = 0, 0.5, 0.9` have one period.

<!-- example: natsci/reference/orbits/period_3.cpp -->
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
  out.writeln("period (s) =", astro::period(e, mu).si_value().items<double>());
}
```

Output

```text
period (s) = [9952.014, 9952.014, 9952.014]
```
<!-- /example -->

### Example 4

A hyperbola has no period.

<!-- example: natsci/reference/orbits/period_4.cpp -->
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
    astro::period(e, mu);
  } catch (const pluss::Error &err) {
    out.writeln(err.message());
  }
}
```

Output

```text
natsci::astro::period: every orbit must be elliptic
```
<!-- /example -->

## See Also

- [`astro::mean_rate`](mean_rate.md) is `2 pi / T`.
- [`astro::advance`](advance.md) moves along the orbit.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="apo.html">
    <span class="label">Previous</span>
    <span class="title">apo</span>
  </a>
  <a class="next-link" href="mean_rate.html">
    <span class="label">Next</span>
    <span class="title">mean_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
