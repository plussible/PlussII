# `astro::advance`

[Back to Orbits](../orbits.md)

Move an orbit forward in time exactly, from its elements or its state.

## Signature

```cpp
template <QuantityRep MuRep, QuantityRep TimeRep>
astro::PropResult astro::advance(
    const astro::Elements& elements,
    const common::Quantity<common::Time, TimeRep>& elapsed,
    const common::Quantity<astro::GravParam, MuRep>& mu,
    const astro::KeplerOptions& options = {});

template <QuantityRep MuRep, QuantityRep TimeRep>
astro::StatePropResult astro::advance(
    const astro::OrbitState& state,
    const common::Quantity<common::Time, TimeRep>& elapsed,
    const common::Quantity<astro::GravParam, MuRep>& mu,
    const astro::KeplerOptions& options = {});
```

## What It Does

Propagates a Kepler orbit by the elapsed time, exactly, without stepping. From elements, the mean anomaly is advanced at the mean rate and Kepler's equation is solved for the new true anomaly (ellipses and hyperbolas); only the phase changes. From a state, the universal-variable form of Kepler's equation is solved by Newton's method and the position and velocity are rebuilt with the Lagrange coefficients, so ellipses, parabolas and hyperbolas are all handled. `elapsed` may be negative to run the orbit backwards, and a series gives a different time to every orbit.

`astro::PropResult` with fields `elements` (the advanced `astro::Elements`) and `solve` (the `astro::KeplerResult` of [`astro::solve_mean`](solve_mean.md)). `astro::StatePropResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `state` | `astro::OrbitState` | The advanced state. |
| `root` | `Series` | The universal anomaly found. |
| `residual` | `Series` | The residual of the universal Kepler equation. |
| `converged` | `Series` | 1 where the solve met the tolerance. |
| `steps` | `std::int64_t` | The Newton iterations used. |

## Parameters

`elements` or `state`
: The orbit to move.

`elapsed`
: The time to advance, a scalar or a series; negative runs backwards.

`mu`
: The gravitational parameter in m^3/s^2.

`opt`
: `astro::KeplerOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `max_steps` | `std::int64_t` | 64 | The most Newton iterations; raise it for eccentricities very near 1. |
| `tolerance` | `double` | 0 | The tolerance on the solution; 0 selects `1e-13` for Float64, `2e-6` for Float32. |
| `check_every` | `std::int64_t` | 4 | Iterations between convergence checks; larger means fewer checks. |
| `strict` | `bool` | `true` | When true an unconverged solve raises an error; when false the `converged` field reports it. |

## Returns

An `astro::PropResult` or an `astro::StatePropResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when `elapsed` is not finite, the shapes or platforms do not match, an elliptic-only call (elements) is given a parabola, a state has zero velocity, is radial, or is at the central body, or (with `strict`) the solve does not converge.

## Practical Examples

### Example 1

Elements: half a period after periapsis the body is at apoapsis, `nu = pi`, whatever the eccentricity. The error from `pi` for three eccentricities.

<!-- example: natsci/reference/orbits/advance_1.cpp -->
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
  const auto e = astro::make_elem(length(pluss::make_series({1.0e7, 1.0e7, 1.0e7})), number(pluss::make_series({0.1, 0.5, 0.9})), number(pluss::make_series({0.2, 0.2, 0.2})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})));
  const auto half = ScalarQuantity<common::Time>::from_si(flat(astro::period(e, mu).si_value())[0] / 2.0);
  const auto next = astro::advance(e, half, mu).elements;
  out.writeln("nu - pi =", flat(next.phase().si_value().sub(std::numbers::pi)));
}
```

Output

```text
nu - pi = [0.000e+00, 0.000e+00, 0.000e+00]
```
<!-- /example -->

### Example 2

A state: a satellite from 6578 km at 10.2 km/s advanced a whole period returns to its start, and its energy never changed.

<!-- example: natsci/reference/orbits/advance_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const auto s = astro::make_state(length(pluss::make_series({6.578e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 10.2e3, 0.0})));
  const double period = flat(astro::period(astro::to_elem(s, mu), mu).si_value())[0];
  const auto r = astro::advance(s, ScalarQuantity<common::Time>::from_si(period), mu);
  out.writeln("period (h) =", period / 3600.0, " distance from the start after one period (m) =", flat(r.state.position().si_value().sub(s.position().si_value()).norm(2.0, -1, false)));
  out.writeln("energy change (J/kg) =", flat(astro::energy(r.state, mu).si_value().sub(astro::energy(s, mu).si_value())), " steps =", r.steps);
}
```

Output

```text
period (h) = 9.793626e+00  distance from the start after one period (m) = [1.484295e-07]
energy change (J/kg) = [0.000000e+00]  steps = 4
```
<!-- /example -->

### Example 3

Lanes in time: one call gives the state at eight times. The distance is the same at times symmetric about periapsis. The distances at the eighths of a period for an orbit started at periapsis.

<!-- example: natsci/reference/orbits/advance_3.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({6.578e6, 0.0, 0.0}).expand({9, 3})), speed(pluss::make_series({0.0, 10.2e3, 0.0}).expand({9, 3})));
  const double period = flat(astro::period(astro::to_elem(astro::make_state(length(pluss::make_series({6.578e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 10.2e3, 0.0}))), mu), mu).si_value())[0];
  const auto t = SeriesQuantity<common::Time>::from_si(pluss::series::arange(0, 9, 1, pluss::ScalarType::Float64).mul(period / 8.0));
  const auto r = astro::advance(s, t, mu);
  out.writeln("distance (km) =", r.state.position().si_value().norm(2.0, -1, false).div(1000.0).items<double>());
}
```

Output

```text
distance (km) = [6578.00, 22070.32, 32565.69, 38136.55, 39900.63, 38136.55, 32565.69, 22070.32, 6578.00]
```
<!-- /example -->

### Example 4

Backwards in time: advancing by `-t` after advancing by `t` restores the state.

<!-- example: natsci/reference/orbits/advance_4.cpp -->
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
  const auto t = ScalarQuantity<common::Time>::from_si(1234.5);
  const auto fwd = astro::advance(s, t, mu).state;
  const auto back = astro::advance(fwd, ScalarQuantity<common::Time>::from_si(-1234.5), mu).state;
  out.writeln("position error (m) =", flat(back.position().si_value().sub(s.position().si_value()).norm(2.0, -1, false)));
}
```

Output

```text
position error (m) = [5.034e-09]
```
<!-- /example -->

### Example 5

A hyperbolic state: the speed falls as the body climbs away from the centre, and the energy stays positive and unchanged.

<!-- example: natsci/reference/orbits/advance_5.cpp -->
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
  const double r = 7.0e6, vesc = std::sqrt(2.0 * 3.986004418e14 / r);
  const auto s = astro::make_state(length(pluss::make_series({r, 0.0, 0.0})), speed(pluss::make_series({0.0, 1.3 * vesc, 0.0})));
  const auto later = astro::advance(s, ScalarQuantity<common::Time>::from_si(36000.0), mu).state;
  out.writeln("distance (km) =", flat(later.position().si_value().norm(2.0, -1, false).div(1000.0)), " speed (km/s) =", flat(later.velocity().si_value().norm(2.0, -1, false).div(1000.0)));
  out.writeln("energy before and after (MJ/kg) =", flat(astro::energy(s, mu).si_value().div(1.0e6)), flat(astro::energy(later, mu).si_value().div(1.0e6)));
}
```

Output

```text
distance (km) = [334710.9753]  speed (km/s) = [8.9979]
energy before and after (MJ/kg) = [39.2906] [39.2906]
```
<!-- /example -->

### Example 6

A state with zero velocity cannot define an orbit and is rejected.

<!-- example: natsci/reference/orbits/advance_6.cpp -->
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
  const auto s = astro::make_state(length(pluss::make_series({7.0e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 0.0, 0.0})));
  try {
    astro::advance(s, ScalarQuantity<common::Time>::from_si(100.0), mu);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::advance: velocity must not be zero
```
<!-- /example -->

## See Also

- [`astro::solve_mean`](solve_mean.md), [`astro::to_mean`](to_mean.md) and [`astro::to_true`](to_true.md) are the steps of the elements form.
- [`astro::period`](period.md) gives the time of one revolution.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="solve_mean.html">
    <span class="label">Previous</span>
    <span class="title">solve_mean</span>
  </a>
  <a class="next-link" href="lambert.html">
    <span class="label">Next</span>
    <span class="title">lambert</span>
  </a>
</div>
<!-- apiref:nav:end -->
