# `mechanics::potential_energy`

[Back to Gravitating bodies](../bodies.md)

The gravitational potential energy of each system.

## Signature

```cpp
common::SeriesQuantity<common::Energy> mechanics::potential_energy(
    const mechanics::Bodies& bodies,
    common::ScalarQuantity<common::GravitationalConstant> constant = codata2022 value,
    common::ScalarQuantity<common::Length> softening = common::ScalarQuantity<common::Length>::from_si(0.0));
```

## What It Does

The energy of all the pairs, {math}`-G \sum_{i<j} m_i m_j / \sqrt{|\mathbf{r}_i - \mathbf{r}_j|^2 + \varepsilon^2}`, which is negative for an attracting system and zero when the bodies are infinitely far apart.

## Parameters

`bodies`
: The system.

`constant`
: The gravitational constant. The default is the CODATA 2022 value; pass `1` for scaled units.

`softening`
: A length added in quadrature to every separation, {math}`r^2 \to r^2 + \varepsilon^2`, so close encounters stay finite. The default `0` is the point-mass force; it must not be negative.

## Returns

A `SeriesQuantity<Energy>` of shape `[...]`, in joules.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when `softening` is negative or not finite.

## Practical Examples

### Example 1

The two bodies with {math}`G = 1`: {math}`-2 \cdot 3 / 2 = -3` J.

<!-- example: natsci/reference/bodies/potential_energy_1.cpp -->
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
  out.writeln("potential energy (J) =", flat(mechanics::potential_energy(pair, unit_g).si_value()));
}
```

Output

```text
potential energy (J) = [-3.0000]
```
<!-- /example -->

### Example 2

Moving the bodies twice as far apart halves the magnitude.

<!-- example: natsci/reference/bodies/potential_energy_2.cpp -->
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
  const auto far = mechanics::make(pair.mass(), length(pair.position().si_value().mul(2.0)), pair.velocity());
  out.writeln("at 2 m =", flat(mechanics::potential_energy(pair, unit_g).si_value()), " at 4 m =", flat(mechanics::potential_energy(far, unit_g).si_value()));
}
```

Output

```text
at 2 m = [-3.0000]  at 4 m = [-1.5000]
```
<!-- /example -->

### Example 3

The potential energy of three equal masses at the corners of a triangle with sides of length 1 is {math}`-3 G m^2`; with a softening of 0.5 it is smaller in size.

<!-- example: natsci/reference/bodies/potential_energy_3.cpp -->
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
  const double h = std::sqrt(3.0) / 2.0;
  const auto b = mechanics::make(mass(pluss::series::make({1.0, 1.0, 1.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {0.5, h, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}})));
  out.writeln("point masses =", flat(mechanics::potential_energy(b, unit_g).si_value()));
  out.writeln("softened 0.5 =", flat(mechanics::potential_energy(b, unit_g, ScalarQuantity<common::Length>::from_si(0.5)).si_value()));
}
```

Output

```text
point masses = [-3.0000]
softened 0.5 = [-2.6833]
```
<!-- /example -->

### Example 4

A negative softening is rejected.

<!-- example: natsci/reference/bodies/potential_energy_4.cpp -->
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
    mechanics::potential_energy(pair, unit_g, ScalarQuantity<common::Length>::from_si(-0.5));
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

- [`mechanics::total_energy`](total_energy.md) adds the kinetic energy.
- [`mechanics::gravity`](gravity.md) is the matching acceleration.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gravity.html">
    <span class="label">Previous</span>
    <span class="title">gravity</span>
  </a>
  <a class="next-link" href="total_energy.html">
    <span class="label">Next</span>
    <span class="title">total_energy</span>
  </a>
</div>
<!-- apiref:nav:end -->
