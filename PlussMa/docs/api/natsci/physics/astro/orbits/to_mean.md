# `astro::to_mean`

[Back to Orbits](../orbits.md)

The mean anomaly from the true anomaly.

## Signature

```cpp
pluss::Series astro::to_mean(
    const pluss::Series& ecc,
    const pluss::Series& phase);
```

## What It Does

Converts the true anomaly {math}`\nu` (the angle of the body from periapsis) to the mean anomaly {math}`M`, which grows linearly in time. For an ellipse it goes through the eccentric anomaly {math}`E`, with {math}`\tan(E/2) = \sqrt{(1-e)/(1+e)}\,\tan(\nu/2)` and {math}`M = E - e\sin E`; for a hyperbola, with the hyperbolic anomaly {math}`H`, {math}`M = e\sinh H - H`. The ellipse result is wrapped to one turn. Plain `Series` arguments, in radians, and an eccentricity per angle.

## Parameters

`ecc`
: The eccentricity of each orbit; not negative and not 1.

`phase`
: The true anomaly in radians, the same shape as `ecc`. For a hyperbola it must lie inside the asymptotes, `1 + e cos(nu) > 0`.

## Returns

A `Series` of the mean anomaly, the same shape.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the shapes or platforms differ, the eccentricity is negative or exactly 1, or a hyperbolic phase lies beyond the asymptote.

## Practical Examples

### Example 1

`e = 0.5` and `nu = pi / 2`: the eccentric anomaly is `pi / 3`, so `M = pi/3 - 0.5 sin(pi/3)`.

<!-- example: natsci/reference/orbits/to_mean_1.cpp -->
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
  const double e = 0.5, nu = std::numbers::pi / 2.0, big_e = 2.0 * std::atan(std::sqrt((1.0 - e) / (1.0 + e)) * std::tan(nu / 2.0));
  out.writeln("M =", flat(astro::to_mean(pluss::make_series({e}), pluss::make_series({nu}))), " E - e sin E =", big_e - e * std::sin(big_e));
}
```

Output

```text
M = [0.614185]  E - e sin E = 0.614185
```
<!-- /example -->

### Example 2

A circular orbit: the mean and the true anomalies are the same angle.

<!-- example: natsci/reference/orbits/to_mean_2.cpp -->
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
  const auto nu = pluss::make_series({0.0, 0.5, 1.5, 3.0});
  out.writeln("M =", flat(astro::to_mean(pluss::make_series({0.0, 0.0, 0.0, 0.0}), nu)), " nu =", flat(nu));
}
```

Output

```text
M = [0.000000, 0.500000, 1.500000, 3.000000]  nu = [0.000000, 0.500000, 1.500000, 3.000000]
```
<!-- /example -->

### Example 3

Lanes: eccentricity from 0.1 to 0.9 at `nu = 1`: the larger the eccentricity, the smaller the mean anomaly reached at a given angle.

<!-- example: natsci/reference/orbits/to_mean_3.cpp -->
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
  const auto m = astro::to_mean(pluss::make_series({0.1, 0.3, 0.6, 0.9}), pluss::make_series({1.0, 1.0, 1.0, 1.0}));
  out.writeln("M =", flat(m));
}
```

Output

```text
M = [0.83848, 0.55530, 0.22827, 0.02725]
```
<!-- /example -->

### Example 4

A hyperbola, `e = 2` at `nu = 1`: `M = e sinh H - H` with `H` from `tanh(H/2) = sqrt((e-1)/(e+1)) tan(nu/2)`.

<!-- example: natsci/reference/orbits/to_mean_4.cpp -->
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
  const double e = 2.0, nu = 1.0, h = 2.0 * std::atanh(std::sqrt((e - 1.0) / (e + 1.0)) * std::tan(nu / 2.0));
  out.writeln("M =", flat(astro::to_mean(pluss::make_series({e}), pluss::make_series({nu}))), " e sinh H - H =", e * std::sinh(h) - h);
}
```

Output

```text
M = [0.747928]  e sinh H - H = 0.747928
```
<!-- /example -->

### Example 5

A negative eccentricity and the parabolic eccentricity 1 are rejected.

<!-- example: natsci/reference/orbits/to_mean_5.cpp -->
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
  try {
    astro::to_mean(pluss::make_series({-0.1}), pluss::make_series({1.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    astro::to_mean(pluss::make_series({1.0}), pluss::make_series({1.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::to_mean: eccentricity must be non-negative
natsci::astro::to_mean: parabolic anomalies require a universal variable representation
```
<!-- /example -->

## See Also

- [`astro::to_true`](to_true.md) goes the other way from the eccentric anomaly.
- [`astro::solve_mean`](solve_mean.md) solves Kepler's equation for the anomaly.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mean_rate.html">
    <span class="label">Previous</span>
    <span class="title">mean_rate</span>
  </a>
  <a class="next-link" href="to_true.html">
    <span class="label">Next</span>
    <span class="title">to_true</span>
  </a>
</div>
<!-- apiref:nav:end -->
