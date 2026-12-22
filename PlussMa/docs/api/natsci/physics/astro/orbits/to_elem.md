# `astro::to_elem`

[Back to Orbits](../orbits.md)

The classical orbital elements of an orbit state.

## Signature

```cpp
template <QuantityRep Rep>
astro::Elements astro::to_elem(
    const astro::OrbitState& state,
    const common::Quantity<astro::GravParam, Rep>& mu,
    const astro::OrbitOptions& options = {});
```

## What It Does

Converts a position and velocity to the six classical elements for a body of gravitational parameter `mu`. The conversion works for ellipses and hyperbolas, and handles the singular cases of a circular orbit (the periapsis angle is then measured as zero) and an equatorial orbit (the node is then zero). Parabolic and radial orbits have no element set and are rejected.

`astro::Elements` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `axis()` | `SeriesQuantity<Length>` | The semi-major axis; positive for an ellipse, negative for a hyperbola. |
| `ecc()` | `SeriesQuantity<Dimensionless>` | The eccentricity; below 1 for an ellipse, above 1 for a hyperbola. |
| `tilt()` | `SeriesQuantity<Dimensionless>` | The inclination of the orbital plane, in radians, from 0 to pi. |
| `node()` | `SeriesQuantity<Dimensionless>` | The longitude of the ascending node, in radians, wrapped to one turn. |
| `peri()` | `SeriesQuantity<Dimensionless>` | The argument of periapsis, in radians, wrapped to one turn. |
| `phase()` | `SeriesQuantity<Dimensionless>` | The true anomaly, in radians, wrapped to one turn. |
| `batch_shape()` | `std::vector<std::int64_t>` | The shape shared by the six fields. |

## Parameters

`state`
: The orbit state, `[..., 3]`.

`mu`
: The gravitational parameter {math}`\mu = GM` of the central body, in m^3/s^2: a scalar, or a series that broadcasts to the batch shape.

`options`
: `astro::OrbitOptions`; `tolerance` is the distance from an eccentricity of 1 and from a zero inclination or eccentricity within which the orbit counts as parabolic, equatorial or circular.

## Returns

An `astro::Elements`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the position is at the central body, the trajectory is radial or parabolic, `mu` is not positive and finite, or its shape does not broadcast.

## Practical Examples

### Example 1

A textbook state vector for a highly eccentric orbit, in km and km/s: semi-major axis `36 127.34` km, eccentricity `0.8329`, inclination `87.87` degrees, node `227.90`, periapsis `53.38`, true anomaly `92.34` degrees.

<!-- example: natsci/reference/orbits/to_elem_1.cpp -->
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
  const double km = 1000.0, deg = std::numbers::pi / 180.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto s = astro::make_state(length(pluss::make_series({6524.834 * km, 6862.875 * km, 6448.296 * km})), speed(pluss::make_series({4.901327 * km, 5.533756 * km, -1.976341 * km})));
  const auto e = astro::to_elem(s, m);
  out.writeln("axis (km) =", flat(e.axis().si_value().div(km)), " ecc =", flat(e.ecc().si_value()));
  out.writeln("angles (deg): inclination", flat(e.tilt().si_value().div(deg)), " node", flat(e.node().si_value().div(deg)), " periapsis", flat(e.peri().si_value().div(deg)), " anomaly", flat(e.phase().si_value().div(deg)));
}
```

Output

```text
axis (km) = [36127.3376]  ecc = [0.8329]
angles (deg): inclination [87.8691]  node [227.8983]  periapsis [53.3849]  anomaly [92.3352]
```
<!-- /example -->

### Example 2

A circular equatorial orbit has no periapsis and no node: the eccentricity and the inclination are zero (to rounding) and the axis is the radius.

<!-- example: natsci/reference/orbits/to_elem_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const double r = 7.0e6, v = std::sqrt(3.986004418e14 / 7.0e6);
  const auto s = astro::make_state(length(pluss::make_series({r, 0.0, 0.0})), speed(pluss::make_series({0.0, v, 0.0})));
  const auto e = astro::to_elem(s, mu);
  out.writeln("axis - radius (m) =", flat(e.axis().si_value().sub(r)), " ecc =", flat(e.ecc().si_value()), " tilt =", flat(e.tilt().si_value()));
}
```

Output

```text
axis - radius (m) = [9.313e-10]  ecc = [1.308e-16]  tilt = [0.000e+00]
```
<!-- /example -->

### Example 3

Round trip over a batch of 3 orbits with different eccentricities: `astro::from_elem` of the elements returns the position to rounding.

<!-- example: natsci/reference/orbits/to_elem_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto s = astro::make_state(length(pluss::make_series({7000000.0, 100000.0, 200000.0, 9000000.0, -3000000.0, 1000000.0, 20000000.0, 5000000.0, -4000000.0}).reshape({3, 3})), speed(pluss::make_series({-300.0, 7400.0, 1200.0, 1000.0, 5000.0, -2000.0, -1500.0, 3000.0, 1000.0}).reshape({3, 3})));
  const auto back = astro::from_elem(astro::to_elem(s, mu), mu);
  out.writeln("position error (m) =", flat(back.position().si_value().sub(s.position().si_value()).norm(2.0, -1, false)));
  out.writeln("velocity error (m/s) =", flat(back.velocity().si_value().sub(s.velocity().si_value()).norm(2.0, -1, false)));
}
```

Output

```text
position error (m) = [4.557e-09, 2.308e-09, 4.393e-09]
velocity error (m/s) = [7.030e-12, 1.702e-12, 6.821e-13]
```
<!-- /example -->

### Example 4

A radial trajectory, where the velocity is along the position, has no orbital plane and is rejected.

<!-- example: natsci/reference/orbits/to_elem_4.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({7.0e6, 0.0, 0.0})), speed(pluss::make_series({1.0e3, 0.0, 0.0})));
  try {
    astro::to_elem(s, mu);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::to_elem: radial trajectories have no orbital plane
```
<!-- /example -->

## See Also

- [`astro::from_elem`](from_elem.md) is the exact inverse.
- [`astro::period`](period.md), [`astro::peri`](peri.md) and [`astro::apo`](apo.md) read the orbit's size.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make_elem.html">
    <span class="label">Previous</span>
    <span class="title">make_elem</span>
  </a>
  <a class="next-link" href="from_elem.html">
    <span class="label">Next</span>
    <span class="title">from_elem</span>
  </a>
</div>
<!-- apiref:nav:end -->
