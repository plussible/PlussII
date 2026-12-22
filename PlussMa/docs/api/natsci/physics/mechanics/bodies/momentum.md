# `mechanics::momentum`

[Back to Gravitating bodies](../bodies.md)

The momentum of every body.

## Signature

```cpp
common::SeriesQuantity<common::Momentum> mechanics::momentum(
    const mechanics::Bodies& bodies);
```

## What It Does

The momentum {math}`m_i \mathbf{v}_i` of each body, one row per body. Use it for the individual momenta; [`mechanics::total_momentum`](total_momentum.md) adds them up.

## Parameters

`bodies`
: The system.

## Returns

A `SeriesQuantity<Momentum>` of shape `[..., bodies, axes]`, in kg m/s.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The two bodies: {math}`2 \times 1.5 = 3` and {math}`3 \times (-1) = -3` kg m/s along y.

<!-- example: natsci/reference/bodies/momentum_1.cpp -->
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
  out.writeln("momenta (kg m/s) =", flat(mechanics::momentum(pair).si_value()));
}
```

Output

```text
momenta (kg m/s) = [0.000, 3.000, 0.000, 0.000, -3.000, 0.000]
```
<!-- /example -->

### Example 2

A body of mass zero carries no momentum however fast it moves.

<!-- example: natsci/reference/bodies/momentum_2.cpp -->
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
  const auto b = mechanics::make(mass(pluss::series::make({4.0, 0.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}})), speed(pluss::series::make({{1.0, 0.0, 0.0}, {9.0, 0.0, 0.0}})));
  out.writeln("momenta (kg m/s) =", flat(mechanics::momentum(b).si_value()));
}
```

Output

```text
momenta (kg m/s) = [4.000, 0.000, 0.000, 0.000, 0.000, 0.000]
```
<!-- /example -->

### Example 3

The shape follows the batch: two systems of two bodies give `[2, 2, 3]`.

<!-- example: natsci/reference/bodies/momentum_3.cpp -->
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
  const auto r = pluss::series::make({{{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}, {{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}}});
  const auto v = pluss::series::make({{{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}}, {{2.0, 0.0, 0.0}, {0.0, 2.0, 0.0}}});
  const auto b = mechanics::make(mass(pluss::series::make({1.0, 2.0})), length(r), speed(v));
  const auto p = mechanics::momentum(b).si_value();
  out.writeln("shape =", p.sizes());
  out.writeln("second system (kg m/s) =", flat(p.select(0, 1)));
}
```

Output

```text
shape = [2, 2, 3]
second system (kg m/s) = [2.000, 0.000, 0.000, 0.000, 4.000, 0.000]
```
<!-- /example -->

## See Also

- [`mechanics::total_momentum`](total_momentum.md) is the sum.
- [`mechanics::kinetic_energy`](kinetic_energy.md) gives the energy of each body.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make.html">
    <span class="label">Previous</span>
    <span class="title">make</span>
  </a>
  <a class="next-link" href="total_momentum.html">
    <span class="label">Next</span>
    <span class="title">total_momentum</span>
  </a>
</div>
<!-- apiref:nav:end -->
