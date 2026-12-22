# `astro::from_elem`

[Back to Orbits](../orbits.md)

The position and velocity of an orbit from its classical elements.

## Signature

```cpp
template <QuantityRep Rep>
astro::OrbitState astro::from_elem(
    const astro::Elements& elements,
    const common::Quantity<astro::GravParam, Rep>& mu);
```

## What It Does

Converts the six classical elements to the position and velocity at the true anomaly given by the elements, for a body of gravitational parameter `mu`. It is the exact inverse of [`astro::to_elem`](to_elem.md). In the orbital plane the position is {math}`r = p/(1 + e\cos\nu)` with the semilatus rectum {math}`p = a(1 - e^2)`, and the plane is then oriented by the inclination, the node and the periapsis angle.

`astro::OrbitState` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `position()` | `SeriesQuantity<Length>` | The position relative to the central body, shape `[..., 3]`. |
| `velocity()` | `SeriesQuantity<Speed>` | The velocity, the same shape. |
| `batch_shape()` | `std::vector<std::int64_t>` | The shape without the last axis of 3. |

## Parameters

`elements`
: The orbital elements.

`mu`
: The gravitational parameter in m^3/s^2: a scalar, or a series broadcasting to the batch shape.

## Returns

An `astro::OrbitState`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when `mu` is not positive and finite, the semilatus rectum is not positive, or the phase lies beyond a hyperbolic asymptote.

## Practical Examples

### Example 1

At periapsis of an equatorial orbit (all angles zero) the position is `a (1 - e)` along x and the speed, from the vis-viva equation, is along y.

<!-- example: natsci/reference/orbits/from_elem_1.cpp -->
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
  const double a = 1.0e7, e = 0.3, zero = 0.0;
  const auto el = astro::make_elem(length(pluss::make_series({a})), number(pluss::make_series({e})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({zero})));
  const auto s = astro::from_elem(el, mu);
  out.writeln("position (km) =", flat(s.position().si_value().div(1000.0)), " a(1 - e) (km) =", a * (1.0 - e) / 1000.0);
  out.writeln("speed (m/s) =", flat(s.velocity().si_value()), " vis-viva =", std::sqrt(3.986004418e14 * (2.0 / (a * (1.0 - e)) - 1.0 / a)));
}
```

Output

```text
position (km) = [7000.000, 0.000, 0.000]  a(1 - e) (km) = 7000.000
speed (m/s) = [-0.000, 8603.825, 0.000]  vis-viva = 8603.825
```
<!-- /example -->

### Example 2

At an arbitrary true anomaly in an inclined orbit the distance from the centre is `p / (1 + e cos nu)`, whatever the orientation.

<!-- example: natsci/reference/orbits/from_elem_2.cpp -->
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
  const double a = 1.2e7, e = 0.4, nu = 1.1;
  const auto el = astro::make_elem(length(pluss::make_series({a})), number(pluss::make_series({e})), number(pluss::make_series({0.9})), number(pluss::make_series({2.0})), number(pluss::make_series({0.7})), number(pluss::make_series({nu})));
  const auto s = astro::from_elem(el, mu);
  out.writeln("distance (km) =", flat(s.position().si_value().norm(2.0, -1, false).div(1000.0)), " p / (1 + e cos nu) (km) =", a * (1.0 - e * e) / (1.0 + e * std::cos(nu)) / 1000.0);
}
```

Output

```text
distance (km) = [8531.9722]  p / (1 + e cos nu) (km) = 8531.9722
```
<!-- /example -->

### Example 3

A hyperbola: negative axis, and the state at `nu = 0.5` has positive energy `-mu / (2 a)`.

<!-- example: natsci/reference/orbits/from_elem_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const double a = -2.0e7;
  const auto el = astro::make_elem(length(pluss::make_series({a})), number(pluss::make_series({1.8})), number(pluss::make_series({0.2})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.5})));
  const auto s = astro::from_elem(el, mu);
  out.writeln("specific energy (J/kg) =", flat(astro::energy(s, mu).si_value()), " -mu / (2 a) =", -3.986004418e14 / (2.0 * a));
}
```

Output

```text
specific energy (J/kg) = [9965011.04]  -mu / (2 a) = 9965011.04
```
<!-- /example -->

### Example 4

A true anomaly beyond the asymptote of a hyperbola, where the orbit does not exist, is rejected.

<!-- example: natsci/reference/orbits/from_elem_4.cpp -->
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
  const double zero = 0.0;
  const auto el = astro::make_elem(length(pluss::make_series({-2.0e7})), number(pluss::make_series({2.0})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({2.5})));
  try {
    astro::from_elem(el, mu);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::from_elem: phase lies beyond a hyperbolic asymptote
```
<!-- /example -->

## See Also

- [`astro::to_elem`](to_elem.md) is the inverse.
- [`astro::advance`](advance.md) moves the elements or the state forward in time.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_elem.html">
    <span class="label">Previous</span>
    <span class="title">to_elem</span>
  </a>
  <a class="next-link" href="ang_mom.html">
    <span class="label">Next</span>
    <span class="title">ang_mom</span>
  </a>
</div>
<!-- apiref:nav:end -->
