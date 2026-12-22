# `mechanics::total_mass`

[Back to Gravitating bodies](../bodies.md)

The total mass of each system.

## Signature

```cpp
common::SeriesQuantity<common::Mass> mechanics::total_mass(
    const mechanics::Bodies& bodies);
```

## What It Does

The sum of the masses of the bodies of each system.

## Parameters

`bodies`
: The system.

## Returns

A `SeriesQuantity<Mass>` of shape `[...]`, one total per system.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The two bodies of the examples.

<!-- example: natsci/reference/bodies/total_mass_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  out.writeln("total mass (kg) =", flat(mechanics::total_mass(pair).si_value()));
}
```

Output

```text
total mass (kg) = [5.00]
```
<!-- /example -->

### Example 2

Three systems with different masses give three totals.

<!-- example: natsci/reference/bodies/total_mass_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto r = pluss::series::make({{{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}, {{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}}, {{0.0, 0.0, 0.0}, {3.0, 0.0, 0.0}}});
  const auto m = pluss::series::make({{1.0, 2.0}, {3.0, 4.0}, {5.0, 0.0}});
  const auto b = mechanics::make(mass(m), length(r), speed(pluss::series::zeros_like(r)));
  out.writeln("total masses (kg) =", flat(mechanics::total_mass(b).si_value()), " shape =", mechanics::total_mass(b).si_value().sizes());
}
```

Output

```text
total masses (kg) = [3.00, 7.00, 5.00]  shape = [3]
```
<!-- /example -->

### Example 3

A tracer of mass zero adds nothing.

<!-- example: natsci/reference/bodies/total_mass_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto b = mechanics::make(mass(pluss::series::make({6.0, 0.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}})));
  out.writeln("total mass (kg) =", flat(mechanics::total_mass(b).si_value()));
}
```

Output

```text
total mass (kg) = [6.00]
```
<!-- /example -->

## See Also

- [`mechanics::center`](center.md) divides by this total.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="total_momentum.html">
    <span class="label">Previous</span>
    <span class="title">total_momentum</span>
  </a>
  <a class="next-link" href="center.html">
    <span class="label">Next</span>
    <span class="title">center</span>
  </a>
</div>
<!-- apiref:nav:end -->
