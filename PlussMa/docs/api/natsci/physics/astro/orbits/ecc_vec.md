# `astro::ecc_vec`

[Back to Orbits](../orbits.md)

The eccentricity vector of an orbit state.

## Signature

```cpp
template <QuantityRep Rep>
common::SeriesQuantity<common::Dimensionless> astro::ecc_vec(
    const astro::OrbitState& state,
    const common::Quantity<astro::GravParam, Rep>& mu);
```

## What It Does

The vector {math}`\mathbf{e} = \left[(v^2 - \mu/r)\mathbf{r} - (\mathbf{r}\cdot\mathbf{v})\mathbf{v}\right]/\mu`, shape `[..., 3]`. It points from the centre to periapsis and its length is the eccentricity, which does not change along a Kepler orbit. A circular orbit gives the zero vector.

## Parameters

`state`
: The orbit state.

`mu`
: The gravitational parameter in m^3/s^2.

## Returns

A `SeriesQuantity<Dimensionless>` of shape `[..., 3]`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the position is at the central body or `mu` is not positive and finite.

## Practical Examples

### Example 1

At periapsis the position is along the eccentricity vector, which has length `e`. An orbit with `e = 0.3`, `a = 10 000` km.

<!-- example: natsci/reference/orbits/ecc_vec_1.cpp -->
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
  const double a = 1.0e7, e = 0.3, zero = 0.0;
  const auto el = astro::make_elem(length(pluss::make_series({a})), number(pluss::make_series({e})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({zero})));
  const auto ev = astro::ecc_vec(astro::from_elem(el, mu), mu).si_value();
  out.writeln("e vector =", flat(ev), " length =", flat(ev.norm(2.0, -1, false)));
}
```

Output

```text
e vector = [0.300000, 0.000000, 0.000000]  length = [0.300000]
```
<!-- /example -->

### Example 2

A circular orbit has the zero vector, to rounding.

<!-- example: natsci/reference/orbits/ecc_vec_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(2));
  const double r = 7.0e6, v = std::sqrt(3.986004418e14 / r);
  const auto s = astro::make_state(length(pluss::make_series({r, 0.0, 0.0})), speed(pluss::make_series({0.0, v, 0.0})));
  out.writeln("|e| =", flat(astro::ecc_vec(s, mu).si_value().norm(2.0, -1, false)));
}
```

Output

```text
|e| = [1.31e-16]
```
<!-- /example -->

### Example 3

Lanes: its length is the eccentricity from `astro::to_elem`, for a batch of orbits.

<!-- example: natsci/reference/orbits/ecc_vec_3.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({7000000.0, 100000.0, 200000.0, 9000000.0, -3000000.0, 1000000.0, 20000000.0, 5000000.0, -4000000.0}).reshape({3, 3})), speed(pluss::make_series({-300.0, 7400.0, 1200.0, 1000.0, 5000.0, -2000.0, -1500.0, 3000.0, 1000.0}).reshape({3, 3})));
  out.writeln("|e vector| =", astro::ecc_vec(s, mu).si_value().norm(2.0, -1, false).items<double>());
  out.writeln("eccentricity from to_elem =", astro::to_elem(s, mu).ecc().si_value().items<double>());
}
```

Output

```text
|e vector| = [0.023967, 0.317996, 0.429155]
eccentricity from to_elem = [0.023967, 0.317996, 0.429155]
```
<!-- /example -->

## See Also

- [`astro::to_elem`](to_elem.md) gives the eccentricity and the angles.
- [`astro::ang_mom`](ang_mom.md) and [`astro::energy`](energy.md) are the other integrals.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="energy.html">
    <span class="label">Previous</span>
    <span class="title">energy</span>
  </a>
  <a class="next-link" href="peri.html">
    <span class="label">Next</span>
    <span class="title">peri</span>
  </a>
</div>
<!-- apiref:nav:end -->
