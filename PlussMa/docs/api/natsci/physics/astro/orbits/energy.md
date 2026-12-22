# `astro::energy`

[Back to Orbits](../orbits.md)

The specific orbital energy of an orbit state.

## Signature

```cpp
template <QuantityRep Rep>
common::SeriesQuantity<astro::SpecEnergy> astro::energy(
    const astro::OrbitState& state,
    const common::Quantity<astro::GravParam, Rep>& mu);
```

## What It Does

The kinetic plus potential energy per unit mass, {math}`\varepsilon = v^2/2 - \mu/r`, in J/kg. It is negative for a bound (elliptic) orbit, zero for a parabola and positive for a hyperbola, and equals {math}`-\mu/(2a)` along a Kepler orbit, which does not change with time.

## Parameters

`state`
: The orbit state.

`mu`
: The gravitational parameter in m^3/s^2.

## Returns

A `SeriesQuantity<SpecEnergy>`, shape the batch shape.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the position is at the central body or `mu` is not positive and finite.

## Practical Examples

### Example 1

A circular orbit at 7000 km has energy `-mu / (2 r)`.

<!-- example: natsci/reference/orbits/energy_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const double r = 7.0e6, v = std::sqrt(3.986004418e14 / r);
  const auto s = astro::make_state(length(pluss::make_series({r, 0.0, 0.0})), speed(pluss::make_series({0.0, v, 0.0})));
  out.writeln("energy (MJ/kg) =", flat(astro::energy(s, mu).si_value().div(1.0e6)), " -mu / (2 r) =", -3.986004418e14 / (2.0 * r) / 1.0e6);
}
```

Output

```text
energy (MJ/kg) = [-28.47146]  -mu / (2 r) = -28.47146
```
<!-- /example -->

### Example 2

The sign decides whether the orbit is closed: launch from 7000 km at 1.0, 1.2 and 1.5 times the circular speed, in one batch.

<!-- example: natsci/reference/orbits/energy_2.cpp -->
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
  const double r = 7.0e6, vc = std::sqrt(3.986004418e14 / r);
  const auto s = astro::make_state(length(pluss::make_series({r, 0.0, 0.0, r, 0.0, 0.0, r, 0.0, 0.0}).reshape({3, 3})), speed(pluss::make_series({0.0, vc, 0.0, 0.0, 1.2 * vc, 0.0, 0.0, 1.5 * vc, 0.0}).reshape({3, 3})));
  const auto e = astro::energy(s, mu).si_value();
  out.writeln("energy (MJ/kg) =", e.div(1.0e6).items<double>(), " (negative means bound; escape speed is", std::sqrt(2.0) * vc, "m/s)");
}
```

Output

```text
energy (MJ/kg) = [-28.471, -15.944, 7.118]  (negative means bound; escape speed is 10671.731 m/s)
```
<!-- /example -->

### Example 3

The energy equals `-mu / (2 a)` of the elements from `astro::to_elem`.

<!-- example: natsci/reference/orbits/energy_3.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({7.0e6, 1.0e5, 2.0e5})), speed(pluss::make_series({-300.0, 7.4e3, 1.2e3})));
  const auto a = astro::to_elem(s, mu).axis().si_value();
  out.writeln("energy (J/kg) =", flat(astro::energy(s, mu).si_value()), " -mu / (2 a) =", flat(a.reciprocal().mul(-3.986004418e14 / 2.0)));
}
```

Output

```text
energy (J/kg) = [-28768890.0]  -mu / (2 a) = [-28768890.0]
```
<!-- /example -->

### Example 4

A position at the centre of the attracting body is rejected.

<!-- example: natsci/reference/orbits/energy_4.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({0.0, 0.0, 0.0})), speed(pluss::make_series({0.0, 7.5e3, 0.0})));
  try {
    astro::energy(s, mu);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::energy: position must not coincide with the primary
```
<!-- /example -->

## See Also

- [`astro::ang_mom`](ang_mom.md) and [`astro::ecc_vec`](ecc_vec.md) are the other integrals of the motion.
- [`astro::to_elem`](to_elem.md) gives the axis, `a = -mu / (2 energy)`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ang_mom.html">
    <span class="label">Previous</span>
    <span class="title">ang_mom</span>
  </a>
  <a class="next-link" href="ecc_vec.html">
    <span class="label">Next</span>
    <span class="title">ecc_vec</span>
  </a>
</div>
<!-- apiref:nav:end -->
