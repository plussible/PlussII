# `mechanics::center_speed`

[Back to Gravitating bodies](../bodies.md)

The velocity of the centre of mass of each system.

## Signature

```cpp
common::SeriesQuantity<common::Speed> mechanics::center_speed(
    const mechanics::Bodies& bodies);
```

## What It Does

The total momentum divided by the total mass: the velocity of the frame in which the system as a whole is at rest.

## Parameters

`bodies`
: The system.

## Returns

A `SeriesQuantity<Speed>` of shape `[..., axes]`, in m/s.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The two bodies have opposite momenta of equal size: the centre is at rest.

<!-- example: natsci/reference/bodies/center_speed_1.cpp -->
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
  out.writeln("centre speed (m/s) =", flat(mechanics::center_speed(pair).si_value()));
}
```

Output

```text
centre speed (m/s) = [0.000, 0.000, 0.000]
```
<!-- /example -->

### Example 2

Adding {math}`(10, 0, 0)` m/s to every velocity adds exactly that to the centre speed.

<!-- example: natsci/reference/bodies/center_speed_2.cpp -->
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
  const auto moved = mechanics::make(pair.mass(), pair.position(), speed(pair.velocity().si_value().add(pluss::series::make({10.0, 0.0, 0.0}))));
  out.writeln("centre speed (m/s) =", flat(mechanics::center_speed(moved).si_value()));
}
```

Output

```text
centre speed (m/s) = [10.000, 0.000, 0.000]
```
<!-- /example -->

### Example 3

Only the heavy body moves: the centre speed is its speed times its share of the mass.

<!-- example: natsci/reference/bodies/center_speed_3.cpp -->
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
  const auto b = mechanics::make(mass(pluss::series::make({9.0, 1.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}})), speed(pluss::series::make({{10.0, 0.0, 0.0}, {0.0, 0.0, 0.0}})));
  out.writeln("centre speed (m/s) =", flat(mechanics::center_speed(b).si_value()), " (9/10 of 10)");
}
```

Output

```text
centre speed (m/s) = [9.000, 0.000, 0.000]  (9/10 of 10)
```
<!-- /example -->

## See Also

- [`mechanics::total_momentum`](total_momentum.md) is the numerator.
- [`mechanics::shift_to_center`](shift_to_center.md) subtracts it from every velocity.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="center.html">
    <span class="label">Previous</span>
    <span class="title">center</span>
  </a>
  <a class="next-link" href="kinetic_energy.html">
    <span class="label">Next</span>
    <span class="title">kinetic_energy</span>
  </a>
</div>
<!-- apiref:nav:end -->
