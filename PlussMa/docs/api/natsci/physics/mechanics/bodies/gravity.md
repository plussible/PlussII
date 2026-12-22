# `mechanics::gravity`

[Back to Gravitating bodies](../bodies.md)

The gravitational acceleration of every body.

## Signature

```cpp
common::SeriesQuantity<common::Acceleration> mechanics::gravity(
    const mechanics::Bodies& bodies,
    common::ScalarQuantity<common::GravitationalConstant> constant = codata2022 value,
    common::ScalarQuantity<common::Length> softening = common::ScalarQuantity<common::Length>::from_si(0.0));
```

## What It Does

The acceleration of each body due to all the others, {math}`\mathbf{a}_i = G \sum_{j \ne i} m_j (\mathbf{r}_j - \mathbf{r}_i) / (|\mathbf{r}_j - \mathbf{r}_i|^2 + \varepsilon^2)^{3/2}`, for every system of the batch at once. A body does not act on itself, and a body of mass zero is accelerated but does not accelerate the others.

## Parameters

`bodies`
: The system.

`constant`
: The gravitational constant. The default is the CODATA 2022 value; pass `1` for scaled units.

`softening`
: A length added in quadrature to every separation, {math}`r^2 \to r^2 + \varepsilon^2`, so close encounters stay finite. The default `0` is the point-mass force; it must not be negative.

## Returns

A `SeriesQuantity<Acceleration>` of shape `[..., bodies, axes]`, in m/s squared.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when `softening` is negative or not finite.

## Practical Examples

### Example 1

The two bodies with {math}`G = 1`: body 1 is pulled by the 3 kg body at distance 2, {math}`3/4 = 0.75`; body 2 by the 2 kg body, {math}`2/4 = 0.5`, in the opposite direction.

<!-- example: natsci/reference/bodies/gravity_1.cpp -->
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
  out.writeln("accelerations (m/s^2) =", flat(mechanics::gravity(pair, unit_g).si_value()));
}
```

Output

```text
accelerations (m/s^2) = [0.7500, 0.0000, 0.0000, -0.5000, 0.0000, 0.0000]
```
<!-- /example -->

### Example 2

Newton's third law: the forces {math}`m_i \mathbf{a}_i` add up to zero.

<!-- example: natsci/reference/bodies/gravity_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(12));
  const auto a = mechanics::gravity(pair, unit_g).si_value();
  const auto force = pair.mass().si_value().unsqueeze(-1).mul(a);
  out.writeln("sum of forces (N) =", flat(force.sum(-2, false)));
}
```

Output

```text
sum of forces (N) = [0.000000000000e+00, 0.000000000000e+00, 0.000000000000e+00]
```
<!-- /example -->

### Example 3

A softening length caps the force at a close approach: two unit masses a distance 0.01 apart, without and with a softening of 0.1.

<!-- example: natsci/reference/bodies/gravity_3.cpp -->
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
  const auto b = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {0.01, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}})));
  const auto soft = ScalarQuantity<common::Length>::from_si(0.1);
  out.writeln("point masses =", flat(mechanics::gravity(b, unit_g).si_value().select(0, 0)));
  out.writeln("softened     =", flat(mechanics::gravity(b, unit_g, soft).si_value().select(0, 0)));
}
```

Output

```text
point masses = [10000.0000, 0.0000, 0.0000]
softened     = [9.8519, 0.0000, 0.0000]
```
<!-- /example -->

### Example 4

A negative softening is rejected.

<!-- example: natsci/reference/bodies/gravity_4.cpp -->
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
  try {
    mechanics::gravity(pair, unit_g, ScalarQuantity<common::Length>::from_si(-1.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics: softening must be finite and non-negative
```
<!-- /example -->

## See Also

- [`mechanics::gravity_step`](gravity_step.md) uses it to advance the system.
- [`mechanics::potential_energy`](potential_energy.md) is the matching energy.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="total_kinetic.html">
    <span class="label">Previous</span>
    <span class="title">total_kinetic</span>
  </a>
  <a class="next-link" href="potential_energy.html">
    <span class="label">Next</span>
    <span class="title">potential_energy</span>
  </a>
</div>
<!-- apiref:nav:end -->
