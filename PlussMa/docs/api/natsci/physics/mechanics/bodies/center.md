# `mechanics::center`

[Back to Gravitating bodies](../bodies.md)

The centre of mass of each system.

## Signature

```cpp
common::SeriesQuantity<common::Length> mechanics::center(
    const mechanics::Bodies& bodies);
```

## What It Does

The mass-weighted mean position {math}`\sum_i m_i \mathbf{r}_i / \sum_i m_i`. It moves in a straight line at constant speed while only internal forces act.

## Parameters

`bodies`
: The system.

## Returns

A `SeriesQuantity<Length>` of shape `[..., axes]`, in metres.

## Errors

Raises no error for a valid system.

## Practical Examples

### Example 1

The centre of the two bodies lies at {math}`(3 \times 2)/5 = 1.2` m, nearer the heavier one.

<!-- example: natsci/reference/bodies/center_1.cpp -->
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
  out.writeln("centre (m) =", flat(mechanics::center(pair).si_value()));
}
```

Output

```text
centre (m) = [1.200, 0.000, 0.000]
```
<!-- /example -->

### Example 2

The Sun and the Earth: the centre of mass is about 450 km from the middle of the Sun.

<!-- example: natsci/reference/bodies/center_2.cpp -->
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
  const double sun = 1.989e30, earth = 5.972e24, au = 1.496e11;
  const auto b = mechanics::make(mass(pluss::series::make({sun, earth})), length(pluss::series::make({{0.0, 0.0, 0.0}, {au, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}, {0.0, 29780.0, 0.0}})));
  out.writeln("offset from the Sun (km) =", flat(mechanics::center(b).si_value().div(1000.0)));
}
```

Output

```text
offset from the Sun (km) = [449.2, 0.0, 0.0]
```
<!-- /example -->

### Example 3

The centre of a binary in uniform motion moves in a straight line: the centre after a time {math}`t` equals the starting centre plus {math}`t` times the centre speed.

<!-- example: natsci/reference/bodies/center_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(9));
  const auto b = mechanics::make(pair.mass(), pair.position(), speed(pair.velocity().si_value().add(pluss::series::make({1.0, 2.0, 0.0}))));
  auto c = b;
  const auto step = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 100; ++k) c = mechanics::gravity_step(c, step, unit_g);
  const auto predicted = mechanics::center(b).si_value().add(mechanics::center_speed(b).si_value().mul(1.0));
  out.writeln("centre after 1 s =", flat(mechanics::center(c).si_value()));
  out.writeln("predicted        =", flat(predicted));
}
```

Output

```text
centre after 1 s = [2.200000000, 2.000000000, 0.000000000]
predicted        = [2.200000000, 2.000000000, 0.000000000]
```
<!-- /example -->

## See Also

- [`mechanics::center_speed`](center_speed.md) is its velocity.
- [`mechanics::shift_to_center`](shift_to_center.md) moves the origin to it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="total_mass.html">
    <span class="label">Previous</span>
    <span class="title">total_mass</span>
  </a>
  <a class="next-link" href="center_speed.html">
    <span class="label">Next</span>
    <span class="title">center_speed</span>
  </a>
</div>
<!-- apiref:nav:end -->
