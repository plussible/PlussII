# `astro::to_true`

[Back to Orbits](../orbits.md)

The true anomaly from the eccentric or hyperbolic anomaly.

## Signature

```cpp
pluss::Series astro::to_true(
    const pluss::Series& ecc,
    const pluss::Series& anomaly);
```

## What It Does

Converts the eccentric anomaly {math}`E` (ellipse) or hyperbolic anomaly {math}`H` (hyperbola), as returned by [`astro::solve_mean`](solve_mean.md), to the true anomaly {math}`\nu`, the angle of the body seen from the central body. For an ellipse {math}`\nu = \operatorname{atan2}(\sqrt{1-e^2}\sin E,\ \cos E - e)`; for a hyperbola {math}`\nu = \operatorname{atan2}(\sqrt{e^2-1}\sinh H,\ e - \cosh H)`. The result is wrapped to one turn.

## Parameters

`ecc`
: The eccentricity of each orbit; not negative and not 1.

`anomaly`
: The eccentric or hyperbolic anomaly, in radians, the same shape as `ecc`.

## Returns

A `Series` of the true anomaly, the same shape.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the shapes or platforms differ, or the eccentricity is negative or exactly 1.

## Practical Examples

### Example 1

`e = 0.5` and `E = pi / 3`: the true anomaly is `pi / 2`.

<!-- example: natsci/reference/orbits/to_true_1.cpp -->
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
  out.writeln("nu =", flat(astro::to_true(pluss::make_series({0.5}), pluss::make_series({std::numbers::pi / 3.0}))), " pi/2 =", std::numbers::pi / 2.0);
}
```

Output

```text
nu = [1.570796]  pi/2 = 1.570796
```
<!-- /example -->

### Example 2

Round trip with `astro::to_mean` and `astro::solve_mean`: the true anomaly goes to the mean anomaly, to the eccentric anomaly and back, and the error is rounding.

<!-- example: natsci/reference/orbits/to_true_2.cpp -->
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
  const auto e = pluss::make_series({0.2, 0.6, 0.9});
  const auto nu = pluss::make_series({0.4, 2.0, 3.0});
  const auto back = astro::to_true(e, astro::solve_mean(e, astro::to_mean(e, nu)).anomaly);
  out.writeln("error of the round trip =", flat(back.sub(nu).abs()));
}
```

Output

```text
error of the round trip = [0.000e+00, 2.220e-16, 0.000e+00]
```
<!-- /example -->

### Example 3

The true anomaly runs ahead of the eccentric anomaly near periapsis: at `E = 1` the true anomaly is larger for a larger eccentricity.

<!-- example: natsci/reference/orbits/to_true_3.cpp -->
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
  out.writeln("nu(E = 1) for e = 0.1, 0.5, 0.9 =", flat(astro::to_true(pluss::make_series({0.1, 0.5, 0.9}), pluss::make_series({1.0, 1.0, 1.0}))));
}
```

Output

```text
nu(E = 1) for e = 0.1, 0.5, 0.9 = [1.08665, 1.51555, 2.34643]
```
<!-- /example -->

### Example 4

A negative eccentricity is rejected.

<!-- example: natsci/reference/orbits/to_true_4.cpp -->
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
    astro::to_true(pluss::make_series({-0.5}), pluss::make_series({1.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::to_true: eccentricity must be non-negative
```
<!-- /example -->

## See Also

- [`astro::to_mean`](to_mean.md) goes from the true anomaly to the mean anomaly.
- [`astro::solve_mean`](solve_mean.md) gives the anomaly.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_mean.html">
    <span class="label">Previous</span>
    <span class="title">to_mean</span>
  </a>
  <a class="next-link" href="solve_mean.html">
    <span class="label">Next</span>
    <span class="title">solve_mean</span>
  </a>
</div>
<!-- apiref:nav:end -->
