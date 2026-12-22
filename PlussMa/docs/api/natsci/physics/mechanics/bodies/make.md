# `mechanics::make`

[Back to Gravitating bodies](../bodies.md)

A system of point masses from masses, positions and velocities.

## Signature

```cpp
mechanics::Bodies mechanics::make(
    const common::SeriesQuantity<common::Mass>& mass,
    const common::SeriesQuantity<common::Length>& position,
    const common::SeriesQuantity<common::Speed>& velocity);
```

## What It Does

Collects the masses, positions and velocities of the bodies of one or many systems. The last two axes of `position` are the bodies and the space axes (one to three of them); leading axes are a batch of independent systems, so one object describes thousands of systems at once. `mass` is broadcast to the shape of the positions without the last axis, so a single list of masses can serve every system of a batch.

`mechanics::Bodies` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `mass()` | `SeriesQuantity<Mass>` | The masses, shape `[..., bodies]`. |
| `position()` | `SeriesQuantity<Length>` | The positions, shape `[..., bodies, axes]`. |
| `velocity()` | `SeriesQuantity<Speed>` | The velocities, the same shape as the positions. |
| `count()` | `std::int64_t` | The number of bodies in each system. |
| `axes()` | `std::int64_t` | The number of space axes, 1 to 3. |

## Parameters

`mass`
: The masses in kilograms, broadcastable to `[..., bodies]`; none negative, and the total of every system positive. A body of mass zero is a tracer that feels the others but does not pull on them.

`position`
: The positions in metres, shape `[..., bodies, axes]` with 1 to 3 axes.

`velocity`
: The velocities in m/s, the same shape, dtype and platform as `position`.

## Returns

A `mechanics::Bodies`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when the position has fewer than two axes, the velocity shape, a dtype or a platform differs, there are no bodies or more than three space axes, the mass does not broadcast, a mass is negative, or a system has no mass at all.

## Practical Examples

### Example 1

Two bodies of mass 2 kg and 3 kg, 2 m apart.

<!-- example: natsci/reference/bodies/make_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <algorithm>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto mass = [](const pluss::Series &s) { return SeriesQuantity<common::Mass>::from_si(s); };
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto unit_g = ScalarQuantity<common::GravitationalConstant>::from_si(1.0);
  // two bodies of mass 2 and 3 kg, 2 m apart on the x axis, moving sideways with zero total momentum
  const auto pair = mechanics::make(mass(pluss::series::make({2.0, 3.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 1.5, 0.0}, {0.0, -1.0, 0.0}})));
  out.print_defaults(PrintOptions{}.fixed(1));
  out.writeln("bodies =", pair.count(), " axes =", pair.axes());
  out.writeln("mass (kg) =", flat(pair.mass().si_value()));
  out.writeln("position (m) =", flat(pair.position().si_value()));
}
```

Output

```text
bodies = 2  axes = 3
mass (kg) = [2.0, 3.0]
position (m) = [0.0, 0.0, 0.0, 2.0, 0.0, 0.0]
```
<!-- /example -->

### Example 2

A batch: three systems of two bodies each. The two masses are written once and broadcast to every system.

<!-- example: natsci/reference/bodies/make_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <algorithm>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto mass = [](const pluss::Series &s) { return SeriesQuantity<common::Mass>::from_si(s); };
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto unit_g = ScalarQuantity<common::GravitationalConstant>::from_si(1.0);
  // two bodies of mass 2 and 3 kg, 2 m apart on the x axis, moving sideways with zero total momentum
  const auto pair = mechanics::make(mass(pluss::series::make({2.0, 3.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 1.5, 0.0}, {0.0, -1.0, 0.0}})));
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto r = pluss::series::make({{{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}, {{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}}, {{0.0, 0.0, 0.0}, {3.0, 0.0, 0.0}}});
  const auto v = pluss::series::make({{{0.0, 0.0, 0.0}, {0.0, 1.0, 0.0}}, {{0.0, 0.0, 0.0}, {0.0, 1.0, 0.0}}, {{0.0, 0.0, 0.0}, {0.0, 1.0, 0.0}}});
  const auto b = mechanics::make(mass(pluss::series::make({5.0, 1.0})), length(r), speed(v));
  out.writeln("mass shape =", b.mass().si_value().sizes(), " position shape =", b.position().si_value().sizes());
  out.writeln("masses of the third system (kg) =", flat(b.mass().si_value().select(0, 2)));
}
```

Output

```text
mass shape = [3, 2]  position shape = [3, 2, 3]
masses of the third system (kg) = [5.0, 1.0]
```
<!-- /example -->

### Example 3

Bodies in a plane: two space axes instead of three.

<!-- example: natsci/reference/bodies/make_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <algorithm>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto mass = [](const pluss::Series &s) { return SeriesQuantity<common::Mass>::from_si(s); };
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto unit_g = ScalarQuantity<common::GravitationalConstant>::from_si(1.0);
  // two bodies of mass 2 and 3 kg, 2 m apart on the x axis, moving sideways with zero total momentum
  const auto pair = mechanics::make(mass(pluss::series::make({2.0, 3.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 1.5, 0.0}, {0.0, -1.0, 0.0}})));
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto b = mechanics::make(mass(pluss::series::make({1.0, 1.0, 1.0})), length(pluss::series::make({{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}})), speed(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}})));
  out.writeln("bodies =", b.count(), " axes =", b.axes());
  out.writeln("potential energy (G = 1) =", flat(mechanics::potential_energy(b, unit_g).si_value()));
}
```

Output

```text
bodies = 3  axes = 2
potential energy (G = 1) = [-2.7071]
```
<!-- /example -->

### Example 4

A negative mass, a system with no mass at all, and four space axes are rejected.

<!-- example: natsci/reference/bodies/make_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <algorithm>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto mass = [](const pluss::Series &s) { return SeriesQuantity<common::Mass>::from_si(s); };
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto unit_g = ScalarQuantity<common::GravitationalConstant>::from_si(1.0);
  // two bodies of mass 2 and 3 kg, 2 m apart on the x axis, moving sideways with zero total momentum
  const auto pair = mechanics::make(mass(pluss::series::make({2.0, 3.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 1.5, 0.0}, {0.0, -1.0, 0.0}})));
  const auto zero3 = speed(pluss::series::make({{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}}));
  const auto where = length(pluss::series::make({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}));
  try {
    mechanics::make(mass(pluss::series::make({1.0, -1.0})), where, zero3);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    mechanics::make(mass(pluss::series::make({0.0, 0.0})), where, zero3);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    const auto four = pluss::series::make({{0.0, 0.0, 0.0, 0.0}, {1.0, 0.0, 0.0, 0.0}});
    mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(four), speed(four));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics::make: mass must be non-negative
natsci::mechanics::make: every batch must have positive total mass
natsci::mechanics::make: expected at least one body and one to three spatial axes
```
<!-- /example -->

## See Also

- [`mechanics::total_mass`](total_mass.md), [`mechanics::center`](center.md): summaries of the system.
- [`mechanics::gravity_step`](gravity_step.md) advances it in time.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="momentum.html">
    <span class="label">Next</span>
    <span class="title">momentum</span>
  </a>
</div>
<!-- apiref:nav:end -->
