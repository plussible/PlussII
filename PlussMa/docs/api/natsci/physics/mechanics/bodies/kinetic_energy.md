# `mechanics::kinetic_energy`

[Back to Gravitating bodies](../bodies.md)

The kinetic energy of every body.

## Signature

```cpp
common::SeriesQuantity<common::Energy> mechanics::kinetic_energy(
    const mechanics::Bodies& bodies);
```

## What It Does

The energy {math}`\tfrac12 m_i |\mathbf{v}_i|^2` of each body, one value per body.

## Parameters

`bodies`
: The system.

## Returns

A `SeriesQuantity<Energy>` of shape `[..., bodies]`, in joules.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The two bodies: {math}`\tfrac12 \cdot 2 \cdot 1.5^2 = 2.25` J and {math}`\tfrac12 \cdot 3 \cdot 1 = 1.5` J.

<!-- example: natsci/reference/bodies/kinetic_energy_1.cpp -->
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
  out.writeln("kinetic energies (J) =", flat(mechanics::kinetic_energy(pair).si_value()));
}
```

Output

```text
kinetic energies (J) = [2.250, 1.500]
```
<!-- /example -->

### Example 2

Speed enters squared: doubling every velocity quadruples every energy.

<!-- example: natsci/reference/bodies/kinetic_energy_2.cpp -->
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
  const auto fast = mechanics::make(pair.mass(), pair.position(), speed(pair.velocity().si_value().mul(2.0)));
  out.writeln("ratio =", flat(mechanics::kinetic_energy(fast).si_value().div(mechanics::kinetic_energy(pair).si_value())));
}
```

Output

```text
ratio = [4.000, 4.000]
```
<!-- /example -->

### Example 3

Three axes count together: a body moving at {math}`(3, 4, 12)` m/s has speed 13 m/s.

<!-- example: natsci/reference/bodies/kinetic_energy_3.cpp -->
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
  const auto b = mechanics::make(mass(pluss::series::make({2.0})), length(pluss::series::make({{0.0, 0.0, 0.0}})), speed(pluss::series::make({{3.0, 4.0, 12.0}})));
  out.writeln("kinetic energy (J) =", flat(mechanics::kinetic_energy(b).si_value()), " (169)");
}
```

Output

```text
kinetic energy (J) = [169.0]  (169)
```
<!-- /example -->

## See Also

- [`mechanics::total_kinetic`](total_kinetic.md) adds the bodies up.
- [`mechanics::potential_energy`](potential_energy.md) is the other part of the energy.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="center_speed.html">
    <span class="label">Previous</span>
    <span class="title">center_speed</span>
  </a>
  <a class="next-link" href="total_kinetic.html">
    <span class="label">Next</span>
    <span class="title">total_kinetic</span>
  </a>
</div>
<!-- apiref:nav:end -->
