# `astro::lambert`

[Back to Orbits](../orbits.md)

The two velocities of the orbit that joins two positions in a given time.

## Signature

```cpp
template <QuantityRep MuRep, QuantityRep TimeRep>
astro::LambertResult astro::lambert(
    const common::SeriesQuantity<common::Length>& start,
    const common::SeriesQuantity<common::Length>& finish,
    const common::Quantity<common::Time, TimeRep>& flight,
    const common::Quantity<astro::GravParam, MuRep>& mu,
    const astro::LambertOptions& options = {});

template <QuantityRep MuRep, QuantityRep TimeRep>
astro::LambertResult astro::lambert(
    const common::SeriesQuantity<common::Length>& start,
    const common::SeriesQuantity<common::Length>& finish,
    const common::Quantity<common::Time, TimeRep>& flight,
    const common::Quantity<astro::GravParam, MuRep>& mu,
    const common::SeriesQuantity<common::Dimensionless>& normal,
    const astro::LambertOptions& options = {});
```

## What It Does

Lambert's problem: find the conic around a body of gravitational parameter `mu` that takes a spacecraft from `start` to `finish` in exactly `flight`. The result is the velocity at the start (`depart`) and at the end (`arrive`) of the transfer; their difference from the velocities of the starting and target orbits are the manoeuvres. The transfer-time equation is solved in a single variable by a third-order iteration, started from a rule that depends on the flight time, so a whole batch of transfers is solved at once. The transfer is less than one revolution, and goes the short way round the plane for the sense chosen: counter-clockwise about the z axis (prograde) by default, or the opposite way (retrograde). The second overload takes a reference `normal` vector that chooses the sense per transfer: the transfer goes counter-clockwise about it.

`astro::LambertOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `sense` | `astro::OrbitSense` | `Prograde` | `Prograde` goes counter-clockwise about the z axis, `Retrograde` clockwise. Ignored by the second overload, where the `normal` chooses. |
| `max_steps` | `std::int64_t` | 15 | The most iterations. |
| `tolerance` | `double` | 0 | The tolerance; 0 selects a default for the dtype. |
| `check_every` | `std::int64_t` | 1 | Iterations between convergence checks. |
| `strict` | `bool` | `true` | When true an unconverged solve raises an error. |

`astro::LambertResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `depart` | `SeriesQuantity<Speed>` | The velocity at the start of the transfer, `[..., 3]`. |
| `arrive` | `SeriesQuantity<Speed>` | The velocity at its end, `[..., 3]`. |
| `root` | `Series` | The solved transfer variable. |
| `residual` | `Series` | The residual of the time equation. |
| `converged` | `Series` | 1 where the solve met the tolerance. |
| `steps` | `std::int64_t` | The iterations used. |

## Parameters

`start`, `finish`
: The two positions, `[..., 3]`, not collinear with the centre.

`flight`
: The time of flight, positive; a scalar or a series.

`mu`
: The gravitational parameter in m^3/s^2.

`normal`
: For the second overload, a vector that fixes the sense; it must not lie in the transfer plane.

`options`
: The Lambert options above.

## Returns

An `astro::LambertResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the shapes, dtypes or platforms differ, the flight time is not positive, a position is at the central body, the two positions are collinear with the centre, the normal is zero or in the plane, or (with `strict`) the solve does not converge.

## Practical Examples

### Example 1

A textbook transfer: from `(5000, 10000, 2100)` km to `(-14600, 2500, 7000)` km in one hour. The departure velocity is `(-5.9925, 1.9254, 3.2456)` km/s and the arrival velocity `(-3.3125, -4.1966, -0.3853)` km/s.

<!-- example: natsci/reference/orbits/lambert_1.cpp -->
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
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r = astro::lambert(length(pluss::make_series({5000.0 * km, 10000.0 * km, 2100.0 * km})), length(pluss::make_series({-14600.0 * km, 2500.0 * km, 7000.0 * km})), ScalarQuantity<common::Time>::from_si(3600.0), m);
  out.writeln("depart (km/s) =", flat(r.depart.si_value().div(km)), " arrive (km/s) =", flat(r.arrive.si_value().div(km)));
  out.writeln("converged =", flat(r.converged.to(pluss::ScalarType::Float64)), " steps =", r.steps);
}
```

Output

```text
depart (km/s) = [-5.9925, 1.9254, 3.2456]  arrive (km/s) = [-3.3125, -4.1966, -0.3853]
converged = [1.0000]  steps = 3
```
<!-- /example -->

### Example 2

Fly it: the satellite launched from the start with the departure velocity arrives at the target position after the flight time. The miss distance in metres.

<!-- example: natsci/reference/orbits/lambert_2.cpp -->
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
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r1 = length(pluss::make_series({5000.0 * km, 10000.0 * km, 2100.0 * km}));
  const auto r2 = length(pluss::make_series({-14600.0 * km, 2500.0 * km, 7000.0 * km}));
  const auto t = ScalarQuantity<common::Time>::from_si(3600.0);
  const auto l = astro::lambert(r1, r2, t, m);
  const auto arrived = astro::advance(astro::make_state(r1, l.depart), t, m).state;
  out.writeln("miss distance (m) =", flat(arrived.position().si_value().sub(r2.si_value()).norm(2.0, -1, false)), " arrival velocity error (m/s) =", flat(arrived.velocity().si_value().sub(l.arrive.si_value()).norm(2.0, -1, false)));
}
```

Output

```text
miss distance (m) = [1.221418e-08]  arrival velocity error (m/s) = [6.866534e-12]
```
<!-- /example -->

### Example 3

The retrograde option sends the transfer the other way round the centre: the departure velocity points to the other side of the line between the two positions.

<!-- example: natsci/reference/orbits/lambert_3.cpp -->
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
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r1 = length(pluss::make_series({7000.0 * km, 0.0, 0.0}));
  const auto r2 = length(pluss::make_series({0.0, 9000.0 * km, 0.0}));
  const auto t = ScalarQuantity<common::Time>::from_si(2400.0);
  astro::LambertOptions retro;
  retro.sense = astro::OrbitSense::Retrograde;
  const auto pro = astro::lambert(r1, r2, t, m);
  const auto ret = astro::lambert(r1, r2, t, m, retro);
  out.writeln("prograde departure (km/s) =", flat(pro.depart.si_value().div(km)), " retrograde =", flat(ret.depart.si_value().div(km)));
}
```

Output

```text
prograde departure (km/s) = [2.6383, 7.0268, 0.0000]  retrograde = [-4.3347, -6.2121, -0.0000]
```
<!-- /example -->

### Example 4

The reference normal overload: a normal along `-z` selects the clockwise transfer, the same as `Retrograde`.

<!-- example: natsci/reference/orbits/lambert_4.cpp -->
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
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r1 = length(pluss::make_series({7000.0 * km, 0.0, 0.0}));
  const auto r2 = length(pluss::make_series({0.0, 9000.0 * km, 0.0}));
  const auto t = ScalarQuantity<common::Time>::from_si(2400.0);
  astro::LambertOptions retro;
  retro.sense = astro::OrbitSense::Retrograde;
  const auto by_option = astro::lambert(r1, r2, t, m, retro);
  const auto by_normal = astro::lambert(r1, r2, t, m, number(pluss::make_series({0.0, 0.0, -1.0})));
  out.writeln("difference of the departure velocities (m/s) =", flat(by_option.depart.si_value().sub(by_normal.depart.si_value()).norm(2.0, -1, false)));
}
```

Output

```text
difference of the departure velocities (m/s) = [0.000e+00]
```
<!-- /example -->

### Example 5

Lanes: three flight times between the same two positions, in one call. Different flight times need different departure speeds; the middle flight time is the slowest of the three.

<!-- example: natsci/reference/orbits/lambert_5.cpp -->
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
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r1 = length(pluss::make_series({7000.0 * km, 0.0, 0.0, 7000.0 * km, 0.0, 0.0, 7000.0 * km, 0.0, 0.0}).reshape({3, 3}));
  const auto r2 = length(pluss::make_series({0.0, 9000.0 * km, 0.0, 0.0, 9000.0 * km, 0.0, 0.0, 9000.0 * km, 0.0}).reshape({3, 3}));
  const auto t = SeriesQuantity<common::Time>::from_si(pluss::make_series({1800.0, 2400.0, 3600.0}));
  const auto l = astro::lambert(r1, r2, t, m);
  out.writeln("departure speed (km/s) =", l.depart.si_value().norm(2.0, -1, false).div(km).items<double>());
}
```

Output

```text
departure speed (km/s) = [8.0005, 7.5058, 7.5998]
```
<!-- /example -->

### Example 6

A flight time of zero, and two positions on a line through the centre (a transfer in no particular plane), are rejected.

<!-- example: natsci/reference/orbits/lambert_6.cpp -->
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
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  try {
    astro::lambert(length(pluss::make_series({7000.0 * km, 0.0, 0.0})), length(pluss::make_series({0.0, 9000.0 * km, 0.0})), ScalarQuantity<common::Time>::from_si(0.0), m);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    astro::lambert(length(pluss::make_series({7000.0 * km, 0.0, 0.0})), length(pluss::make_series({-9000.0 * km, 0.0, 0.0})), ScalarQuantity<common::Time>::from_si(3000.0), m);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::lambert: flight time must be positive
natsci::astro::lambert: collinear endpoints do not define a unique transfer plane
```
<!-- /example -->

## See Also

- [`astro::advance`](advance.md) flies the departure state to check the transfer.
- [`astro::to_elem`](to_elem.md) gives the elements of the transfer orbit.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="advance.html">
    <span class="label">Previous</span>
    <span class="title">advance</span>
  </a>
</div>
<!-- apiref:nav:end -->
