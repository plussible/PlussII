# `mechanics::total_kinetic`

[Back to Gravitating bodies](../bodies.md)

The total kinetic energy of each system.

## Signature

```cpp
common::SeriesQuantity<common::Energy> mechanics::total_kinetic(
    const mechanics::Bodies& bodies);
```

## What It Does

The sum of [`mechanics::kinetic_energy`](kinetic_energy.md) over the bodies of each system.

## Parameters

`bodies`
: The system.

## Returns

A `SeriesQuantity<Energy>` of shape `[...]`.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The two bodies: 2.25 J plus 1.5 J.

<!-- example: natsci/reference/bodies/total_kinetic_1.cpp -->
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
  out.writeln("total kinetic energy (J) =", flat(mechanics::total_kinetic(pair).si_value()));
}
```

Output

```text
total kinetic energy (J) = [3.750]
```
<!-- /example -->

### Example 2

Several systems: one value each.

<!-- example: natsci/reference/bodies/total_kinetic_2.cpp -->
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
  const auto r = pluss::series::make({{{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}, {{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}});
  const auto v = pluss::series::make({{{1.0, 0.0, 0.0}, {0.0, 0.0, 0.0}}, {{2.0, 0.0, 0.0}, {0.0, 0.0, 0.0}}});
  const auto b = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(r), speed(v));
  out.writeln("total kinetic energies (J) =", flat(mechanics::total_kinetic(b).si_value()));
}
```

Output

```text
total kinetic energies (J) = [0.500, 2.000]
```
<!-- /example -->

### Example 3

The kinetic energy of the circular binary stays near its starting value: every body keeps almost the same speed.

<!-- example: natsci/reference/bodies/total_kinetic_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto step = ScalarQuantity<common::Time>::from_si(0.01);
  auto b = binary;
  for (int k = 0; k < 300; ++k) b = mechanics::gravity_step(b, step, unit_g);
  out.writeln("before =", flat(mechanics::total_kinetic(binary).si_value()), " after 3 time units =", flat(mechanics::total_kinetic(b).si_value()));
}
```

Output

```text
before = [0.50000000]  after 3 time units = [0.49996369]
```
<!-- /example -->

## See Also

- [`mechanics::total_energy`](total_energy.md) adds the potential energy.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kinetic_energy.html">
    <span class="label">Previous</span>
    <span class="title">kinetic_energy</span>
  </a>
  <a class="next-link" href="gravity.html">
    <span class="label">Next</span>
    <span class="title">gravity</span>
  </a>
</div>
<!-- apiref:nav:end -->
