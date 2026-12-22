# `astro::ang_mom`

[Back to Orbits](../orbits.md)

The specific angular momentum vector of an orbit state.

## Signature

```cpp
common::SeriesQuantity<astro::SpecAngMom> astro::ang_mom(
    const astro::OrbitState& state);
```

## What It Does

The cross product {math}`\mathbf{h} = \mathbf{r}\times\mathbf{v}`, in m^2/s, shape `[..., 3]`. It is perpendicular to the orbital plane and does not change along a Kepler orbit; its length is {math}`\sqrt{\mu p}`.

## Parameters

`state`
: The orbit state.

## Returns

A `SeriesQuantity<SpecAngMom>` of shape `[..., 3]`.

## Errors

None are raised.

## Practical Examples

### Example 1

A circular orbit at 7000 km: `|h| = sqrt(mu r)`, along the z axis for a counter-clockwise orbit in the xy plane.

<!-- example: natsci/reference/orbits/ang_mom_1.cpp -->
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
  const double r = 7.0e6, v = std::sqrt(3.986004418e14 / r);
  const auto s = astro::make_state(length(pluss::make_series({r, 0.0, 0.0})), speed(pluss::make_series({0.0, v, 0.0})));
  const auto h = astro::ang_mom(s).si_value();
  out.writeln("h (m^2/s) =", flat(h), " sqrt(mu r) =", std::sqrt(3.986004418e14 * r));
}
```

Output

```text
h (m^2/s) = [0.0, 0.0, 52822373030.8]  sqrt(mu r) = 52822373030.8
```
<!-- /example -->

### Example 2

Lanes: three satellites, in the xy plane (counter-clockwise), the xz plane and retrograde in the xy plane. The direction of `h` follows the sense of motion.

<!-- example: natsci/reference/orbits/ang_mom_2.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({7000000.0, 0.0, 0.0, 7000000.0, 0.0, 0.0, 7000000.0, 0.0, 0.0}).reshape({3, 3})), speed(pluss::make_series({0.0, 7500.0, 0.0, 0.0, 0.0, 7500.0, 0.0, -7500.0, 0.0}).reshape({3, 3})));
    out.writeln("h (1e9 m^2/s), three components for each of the three satellites =", flat(astro::ang_mom(s).si_value().div(1.0e9)));
}
```

Output

```text
h (1e9 m^2/s), three components for each of the three satellites = [0.000, 0.000, 52.500, 0.000, -52.500, 0.000, 0.000, 0.000, -52.500]
```
<!-- /example -->

### Example 3

It does not change along the orbit: `h` after a third of a period differs from the start by rounding.

<!-- example: natsci/reference/orbits/ang_mom_3.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({7.0e6, 1.0e5, 2.0e5})), speed(pluss::make_series({-300.0, 7.4e3, 1.2e3})));
  const double period = flat(astro::period(astro::to_elem(s, mu), mu).si_value())[0];
  const auto later = astro::advance(s, ScalarQuantity<common::Time>::from_si(period / 3.0), mu).state;
  out.writeln("change of h (m^2/s) =", flat(astro::ang_mom(later).si_value().sub(astro::ang_mom(s).si_value())));
}
```

Output

```text
change of h (m^2/s) = [0.000e+00, -1.907e-06, 7.629e-06]
```
<!-- /example -->

## See Also

- [`astro::energy`](energy.md) and [`astro::ecc_vec`](ecc_vec.md) are the other conserved quantities.
- [`astro::advance`](advance.md) moves the state along its orbit.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_elem.html">
    <span class="label">Previous</span>
    <span class="title">from_elem</span>
  </a>
  <a class="next-link" href="energy.html">
    <span class="label">Next</span>
    <span class="title">energy</span>
  </a>
</div>
<!-- apiref:nav:end -->
