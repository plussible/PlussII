# `mechanics::angular_momentum`

[Back to Gravitating bodies](../bodies.md)

The total angular momentum of each system about the origin.

## Signature

```cpp
common::SeriesQuantity<common::AngularMomentum> mechanics::angular_momentum(
    const mechanics::Bodies& bodies);
```

## What It Does

The vector sum {math}`\sum_i m_i\, \mathbf{r}_i \times \mathbf{v}_i` about the origin of the coordinates. It is constant while only central forces between the bodies act, and it needs three space axes.

## Parameters

`bodies`
: The system, with three axes.

## Returns

A `SeriesQuantity<AngularMomentum>` of shape `[..., 3]`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when the system does not have exactly three axes.

## Practical Examples

### Example 1

The circular binary has the angular momentum {math}`\mu \sqrt{G M r} = 0.5 \sqrt{2} \approx 0.7071` along z.

<!-- example: natsci/reference/bodies/angular_momentum_1.cpp -->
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
  // two unit masses one unit apart on a circular orbit about their common centre, with the constant G = 1
  const double v = std::sqrt(0.5);
  const auto binary = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(pluss::series::make({{-0.5, 0.0, 0.0}, {0.5, 0.0, 0.0}})), speed(pluss::series::make({{0.0, -v, 0.0}, {0.0, v, 0.0}})));
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("L =", flat(mechanics::angular_momentum(binary).si_value()));
}
```

Output

```text
L = [0.000000, 0.000000, 0.707107]
```
<!-- /example -->

### Example 2

Angular momentum is conserved while the binary moves: after 300 steps it is unchanged.

<!-- example: natsci/reference/bodies/angular_momentum_2.cpp -->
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
  // two unit masses one unit apart on a circular orbit about their common centre, with the constant G = 1
  const double v = std::sqrt(0.5);
  const auto binary = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(pluss::series::make({{-0.5, 0.0, 0.0}, {0.5, 0.0, 0.0}})), speed(pluss::series::make({{0.0, -v, 0.0}, {0.0, v, 0.0}})));
  out.print_defaults(PrintOptions{}.sci(3));
  auto b = binary;
  const auto step = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 300; ++k) b = mechanics::gravity_step(b, step, unit_g);
  out.writeln("change of L =", flat(mechanics::angular_momentum(b).si_value().sub(mechanics::angular_momentum(binary).si_value())));
}
```

Output

```text
change of L = [0.000e+00, 0.000e+00, -1.665e-15]
```
<!-- /example -->

### Example 3

Bodies in a plane have no three-axis vector.

<!-- example: natsci/reference/bodies/angular_momentum_3.cpp -->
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
  const auto b = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(pluss::series::make({{0.0, 0.0}, {1.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0}, {0.0, 1.0}})));
  try {
    mechanics::angular_momentum(b);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics::angular_momentum: expected exactly three axes
```
<!-- /example -->

## See Also

- [`mechanics::total_energy`](total_energy.md) is the other constant.
- [`mechanics::shift_to_center`](shift_to_center.md) moves the origin to the centre of mass.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="total_energy.html">
    <span class="label">Previous</span>
    <span class="title">total_energy</span>
  </a>
  <a class="next-link" href="shift_to_center.html">
    <span class="label">Next</span>
    <span class="title">shift_to_center</span>
  </a>
</div>
<!-- apiref:nav:end -->
