# `mechanics::shift_to_center`

[Back to Gravitating bodies](../bodies.md)

The system seen from its centre of mass.

## Signature

```cpp
mechanics::Bodies mechanics::shift_to_center(
    const mechanics::Bodies& bodies);
```

## What It Does

Subtracts the centre position from every position and the centre speed from every velocity, so that the centre of mass sits at the origin and the total momentum is zero. The masses, the separations and the relative velocities are unchanged.

## Parameters

`bodies`
: The system.

## Returns

A new `mechanics::Bodies`.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The two bodies after the shift: the centre is at the origin, the speed of the centre is zero.

<!-- example: natsci/reference/bodies/shift_to_center_1.cpp -->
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
  const auto s = mechanics::shift_to_center(pair);
  out.writeln("positions (m) =", flat(s.position().si_value()));
  out.writeln("centre (m) =", flat(mechanics::center(s).si_value()), " centre speed =", flat(mechanics::center_speed(s).si_value()));
}
```

Output

```text
positions (m) = [-1.2000, 0.0000, 0.0000, 0.8000, 0.0000, 0.0000]
centre (m) = [0.0000, 0.0000, 0.0000]  centre speed = [0.0000, 0.0000, 0.0000]
```
<!-- /example -->

### Example 2

A system with a bulk drift: the shifted system has the internal motion only, with less kinetic energy; the energy of the internal motion is unchanged.

<!-- example: natsci/reference/bodies/shift_to_center_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto drifting = mechanics::make(pair.mass(), pair.position(), speed(pair.velocity().si_value().add(pluss::series::make({5.0, 0.0, 0.0}))));
  out.writeln("kinetic energy with drift =", flat(mechanics::total_kinetic(drifting).si_value()), " after the shift =", flat(mechanics::total_kinetic(mechanics::shift_to_center(drifting)).si_value()));
}
```

Output

```text
kinetic energy with drift = [66.250]  after the shift = [3.750]
```
<!-- /example -->

### Example 3

The distance between the bodies does not change.

<!-- example: natsci/reference/bodies/shift_to_center_3.cpp -->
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
  const auto s = mechanics::shift_to_center(pair);
  const auto d = [&](const mechanics::Bodies &b) { return b.position().si_value().select(0, 1).sub(b.position().si_value().select(0, 0)).norm(2.0, -1, false); };
  out.writeln("before =", flat(d(pair)), " after =", flat(d(s)));
}
```

Output

```text
before = [2.0000]  after = [2.0000]
```
<!-- /example -->

## See Also

- [`mechanics::center`](center.md) and [`mechanics::center_speed`](center_speed.md) are the quantities removed.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="angular_momentum.html">
    <span class="label">Previous</span>
    <span class="title">angular_momentum</span>
  </a>
  <a class="next-link" href="leapfrog.html">
    <span class="label">Next</span>
    <span class="title">leapfrog</span>
  </a>
</div>
<!-- apiref:nav:end -->
