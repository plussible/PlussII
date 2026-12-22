# `astro::make_elem`

[Back to Orbits](../orbits.md)

Orbital elements from the six classical element values.

## Signature

```cpp
astro::Elements astro::make_elem(
    const common::SeriesQuantity<common::Length>& axis,
    const common::SeriesQuantity<common::Dimensionless>& ecc,
    const common::SeriesQuantity<common::Dimensionless>& tilt,
    const common::SeriesQuantity<common::Dimensionless>& node,
    const common::SeriesQuantity<common::Dimensionless>& peri,
    const common::SeriesQuantity<common::Dimensionless>& phase,
    const astro::OrbitOptions& options = {});
```

## What It Does

Collects the six classical elements of an orbit: semi-major axis, eccentricity, inclination, longitude of the ascending node, argument of periapsis and true anomaly. All six series have the same shape, one entry per orbit. The angles are in radians; the node, the periapsis angle and the phase are wrapped to one turn, so an angle of 7 rad is stored as `7 - 2 pi`. An ellipse has a positive axis and an eccentricity below 1, a hyperbola a negative axis and an eccentricity above 1. A parabola has no semi-major axis and is rejected.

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

`astro::OrbitOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `tolerance` | `double` | `1e-10` | The distance from an eccentricity of 1 within which an orbit counts as parabolic and is rejected. Lower it to accept orbits very close to a parabola. |

## Parameters

`axis`, `ecc`, `tilt`, `node`, `peri`, `phase`
: The six elements, one value per orbit, all the same shape.

`options`
: The orbit options above.

## Returns

An `astro::Elements`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the shapes differ, the eccentricity is negative or within the tolerance of 1, an ellipse has a non-positive axis or a hyperbola a non-negative one, or the inclination is outside `[0, pi]`.

## Practical Examples

### Example 1

The elements of a geostationary-type orbit: axis `42 164` km, a small eccentricity and a small inclination.

<!-- example: natsci/reference/orbits/make_elem_1.cpp -->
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
  const auto e = astro::make_elem(length(pluss::make_series({4.2164e7})), number(pluss::make_series({0.001})), number(pluss::make_series({0.05})), number(pluss::make_series({1.0})), number(pluss::make_series({2.0})), number(pluss::make_series({0.5})));
  out.writeln("axis (km) =", flat(e.axis().si_value().div(1000.0)), " ecc =", flat(e.ecc().si_value()), " tilt =", flat(e.tilt().si_value()), " phase =", flat(e.phase().si_value()), " shape =", e.batch_shape());
}
```

Output

```text
axis (km) = [42164.0000]  ecc = [0.0010]  tilt = [0.0500]  phase = [0.5000]  shape = [1]
```
<!-- /example -->

### Example 2

Angles beyond one turn are wrapped: a node of `7` rad and a periapsis angle of `-1` rad are stored as `7 - 2 pi` and `2 pi - 1`.

<!-- example: natsci/reference/orbits/make_elem_2.cpp -->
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
  const auto e = astro::make_elem(length(pluss::make_series({7.0e6})), number(pluss::make_series({0.1})), number(pluss::make_series({0.5})), number(pluss::make_series({7.0})), number(pluss::make_series({-1.0})), number(pluss::make_series({0.0})));
  out.writeln("node =", flat(e.node().si_value()), " (7 - 2 pi =", 7.0 - 2.0 * std::numbers::pi, ")");
  out.writeln("peri =", flat(e.peri().si_value()), " (2 pi - 1 =", 2.0 * std::numbers::pi - 1.0, ")");
}
```

Output

```text
node = [0.716815]  (7 - 2 pi = 0.716815 )
peri = [5.283185]  (2 pi - 1 = 5.283185 )
```
<!-- /example -->

### Example 3

A hyperbolic flyby: eccentricity `1.5` and a negative axis `-20 000` km.

<!-- example: natsci/reference/orbits/make_elem_3.cpp -->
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
  const auto e = astro::make_elem(length(pluss::make_series({-2.0e7})), number(pluss::make_series({1.5})), number(pluss::make_series({0.3})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.4})));
  out.writeln("axis (km) =", flat(e.axis().si_value().div(1000.0)), " ecc =", flat(e.ecc().si_value()), " periapsis (km) =", flat(astro::peri(e).si_value().div(1000.0)));
}
```

Output

```text
axis (km) = [-20000.00]  ecc = [1.50]  periapsis (km) = [10000.00]
```
<!-- /example -->

### Example 4

An eccentricity of exactly 1 (a parabola) and an ellipse with a negative axis are rejected.

<!-- example: natsci/reference/orbits/make_elem_4.cpp -->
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
  const auto zero = number(pluss::make_series({0.0}));
  try {
    astro::make_elem(length(pluss::make_series({7.0e6})), number(pluss::make_series({1.0})), zero, zero, zero, zero);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    astro::make_elem(length(pluss::make_series({-7.0e6})), number(pluss::make_series({0.2})), zero, zero, zero, zero);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::make_elem: parabolic orbits are singular in this element set
natsci::astro::make_elem: elliptic orbits require a positive axis and hyperbolic orbits require a negative axis
```
<!-- /example -->

## See Also

- [`astro::to_elem`](to_elem.md) computes the elements from a state; [`astro::from_elem`](from_elem.md) goes back.
- [`astro::make_state`](make_state.md) makes the other representation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make_state.html">
    <span class="label">Previous</span>
    <span class="title">make_state</span>
  </a>
  <a class="next-link" href="to_elem.html">
    <span class="label">Next</span>
    <span class="title">to_elem</span>
  </a>
</div>
<!-- apiref:nav:end -->
