# `mechanics::total_momentum`

[Back to Gravitating bodies](../bodies.md)

The total momentum of each system.

## Signature

```cpp
common::SeriesQuantity<common::Momentum> mechanics::total_momentum(
    const mechanics::Bodies& bodies);
```

## What It Does

The vector sum of the momenta of all the bodies of a system. It is constant while only internal forces act, which makes it a check on any integration of [`mechanics::gravity`](gravity.md).

## Parameters

`bodies`
: The system.

## Returns

A `SeriesQuantity<Momentum>` of shape `[..., axes]`.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The two bodies move in opposite directions with equal momenta: the total is zero.

<!-- example: natsci/reference/bodies/total_momentum_1.cpp -->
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
  out.writeln("total momentum (kg m/s) =", flat(mechanics::total_momentum(pair).si_value()));
}
```

Output

```text
total momentum (kg m/s) = [0.000, 0.000, 0.000]
```
<!-- /example -->

### Example 2

Giving every body the same extra velocity adds the total mass times that velocity.

<!-- example: natsci/reference/bodies/total_momentum_2.cpp -->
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
  const auto boost = pluss::series::make({10.0, 0.0, 0.0});
  const auto moved = mechanics::make(pair.mass(), pair.position(), speed(pair.velocity().si_value().add(boost)));
  out.writeln("total mass (kg) =", flat(mechanics::total_mass(moved).si_value()), " total momentum (kg m/s) =", flat(mechanics::total_momentum(moved).si_value()));
}
```

Output

```text
total mass (kg) = [5.000]  total momentum (kg m/s) = [50.000, 0.000, 0.000]
```
<!-- /example -->

### Example 3

The total momentum does not change while the bodies attract each other: a binary advanced for 200 steps.

<!-- example: natsci/reference/bodies/total_momentum_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(12));
  const auto step = ScalarQuantity<common::Time>::from_si(0.02);
  auto b = binary;
  for (int k = 0; k < 200; ++k) b = mechanics::gravity_step(b, step, unit_g);
  out.writeln("total momentum after 200 steps =", flat(mechanics::total_momentum(b).si_value()));
}
```

Output

```text
total momentum after 200 steps = [0.000000000000e+00, 0.000000000000e+00, 0.000000000000e+00]
```
<!-- /example -->

## See Also

- [`mechanics::momentum`](momentum.md) gives the terms of the sum.
- [`mechanics::center_speed`](center_speed.md) is the total momentum divided by the total mass.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="momentum.html">
    <span class="label">Previous</span>
    <span class="title">momentum</span>
  </a>
  <a class="next-link" href="total_mass.html">
    <span class="label">Next</span>
    <span class="title">total_mass</span>
  </a>
</div>
<!-- apiref:nav:end -->
