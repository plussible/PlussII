# `mechanics::gravity_step`

[Back to Gravitating bodies](../bodies.md)

One leapfrog step of the system under its own gravity.

## Signature

```cpp
mechanics::Bodies mechanics::gravity_step(
    const mechanics::Bodies& bodies,
    common::ScalarQuantity<common::Time> step,
    common::ScalarQuantity<common::GravitationalConstant> constant = codata2022 value,
    common::ScalarQuantity<common::Length> softening = common::ScalarQuantity<common::Length>::from_si(0.0));
```

## What It Does

One step of [`mechanics::leapfrog`](leapfrog.md) with [`mechanics::gravity`](gravity.md) as the acceleration. Repeat it in a loop to follow the motion of the bodies; every system of a batch advances at once.

## Parameters

`bodies`
: The system at the start of the step.

`step`
: The time step, finite and positive.

`constant`
: The gravitational constant. The default is the CODATA 2022 value; pass `1` for scaled units.

`softening`
: A length added in quadrature to every separation, {math}`r^2 \to r^2 + \varepsilon^2`, so close encounters stay finite. The default `0` is the point-mass force; it must not be negative.

## Returns

The system after one step, a new `mechanics::Bodies`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when the step is not finite and positive or the softening is negative.

## Practical Examples

### Example 1

The circular binary advanced for one period returns to where it started.

<!-- example: natsci/reference/bodies/gravity_step_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const double period = 2.0 * std::numbers::pi / std::sqrt(2.0);
  const int n = 400;
  const auto step = ScalarQuantity<common::Time>::from_si(period / n);
  auto b = binary;
  for (int k = 0; k < n; ++k) b = mechanics::gravity_step(b, step, unit_g);
  out.writeln("position error after one period =", flat(b.position().si_value().sub(binary.position().si_value()).abs()));
}
```

Output

```text
position error after one period = [6.6741e-08, 2.5834e-04, 0.0000e+00, 6.6741e-08, 2.5834e-04, 0.0000e+00]
```
<!-- /example -->

### Example 2

The figure-eight orbit of three equal masses in a plane (a periodic solution with period 6.32591398 for {math}`G = 1`): after one period the bodies are back at the start.

<!-- example: natsci/reference/bodies/gravity_step_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const double p1 = 0.97000436, p2 = 0.24308753, w1 = 0.466203685, w2 = 0.43236573;
  const auto start = mechanics::make(mass(pluss::series::make({1.0, 1.0, 1.0})), length(pluss::series::make({{-p1, p2}, {0.0, 0.0}, {p1, -p2}})), speed(pluss::series::make({{w1, w2}, {-2.0 * w1, -2.0 * w2}, {w1, w2}})));
  const double period = 6.32591398;
  const int n = 2000;
  const auto step = ScalarQuantity<common::Time>::from_si(period / n);
  auto b = start;
  double worst = 0.0;
  for (int k = 0; k < n; ++k) {
    b = mechanics::gravity_step(b, step, unit_g);
    worst = std::max(worst, flat(mechanics::total_energy(b, unit_g).si_value().sub(mechanics::total_energy(start, unit_g).si_value()).abs()).front());
  }
  out.writeln("distance from the start after one period =", flat(b.position().si_value().sub(start.position().si_value()).norm(2.0, -1, false)));
  out.writeln("largest energy change along the way =", worst);
}
```

Output

```text
distance from the start after one period = [2.685121e-05, 4.967423e-05, 2.531136e-05]
largest energy change along the way = 6.340701e-07
```
<!-- /example -->

### Example 3

A batch of three circular binaries of different size advance together in one call; the total energy of each is kept.

<!-- example: natsci/reference/bodies/gravity_step_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const auto r = pluss::series::make({{{-0.5, 0.0, 0.0}, {0.5, 0.0, 0.0}}, {{-1.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}, {{-2.0, 0.0, 0.0}, {2.0, 0.0, 0.0}}});
  const auto v = pluss::series::make({{{0.0, -std::sqrt(0.5), 0.0}, {0.0, std::sqrt(0.5), 0.0}}, {{0.0, -std::sqrt(0.25), 0.0}, {0.0, std::sqrt(0.25), 0.0}}, {{0.0, -std::sqrt(0.125), 0.0}, {0.0, std::sqrt(0.125), 0.0}}});
  const auto start = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(r), speed(v));
  // all three have the same angular period fraction: step through the period of the smallest one
  const double period = 2.0 * std::numbers::pi / std::sqrt(2.0);
  const int n = 400;
  auto b = start;
  for (int k = 0; k < n; ++k) b = mechanics::gravity_step(b, ScalarQuantity<common::Time>::from_si(period / n), unit_g);
  out.writeln("total energy of the three (before) =", flat(mechanics::total_energy(start, unit_g).si_value()));
  out.writeln("total energy of the three (after)  =", flat(mechanics::total_energy(b, unit_g).si_value()));
}
```

Output

```text
total energy of the three (before) = [-5.000000e-01, -2.500000e-01, -1.250000e-01]
total energy of the three (after)  = [-5.000000e-01, -2.500000e-01, -1.250000e-01]
```
<!-- /example -->

### Example 4

A step that is zero is rejected.

<!-- example: natsci/reference/bodies/gravity_step_4.cpp -->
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
    mechanics::gravity_step(pair, ScalarQuantity<common::Time>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics::leapfrog: step must be finite and positive
```
<!-- /example -->

## See Also

- [`mechanics::leapfrog`](leapfrog.md) takes an acceleration of your own.
- [`mechanics::total_energy`](total_energy.md) and [`mechanics::angular_momentum`](angular_momentum.md) check a run.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="leapfrog.html">
    <span class="label">Previous</span>
    <span class="title">leapfrog</span>
  </a>
</div>
<!-- apiref:nav:end -->
