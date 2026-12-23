# `mechanics::leapfrog`

[Back to Gravitating bodies](../bodies.md)

One kick-drift step of a system under any acceleration.

## Signature

```cpp
template <typename AccelerationFn>
mechanics::Bodies mechanics::leapfrog(
    const mechanics::Bodies& bodies,
    common::ScalarQuantity<common::Time> step,
    AccelerationFn&& acceleration);
```

## What It Does

Advances the system by one step with the drift-kick-drift leapfrog rule: the positions move half a step, the velocities change by the acceleration found there times the whole step, and the positions move the second half. It is second order in the step, reversible, and keeps the energy of the motion close to its starting value for many orbits. Use it with an acceleration of your own (a fixed attractor, drag, a driven force); [`mechanics::gravity_step`](gravity_step.md) is the same step with the mutual gravity of the bodies.

## Parameters

`bodies`
: The system at the start of the step.

`step`
: The time step, finite and positive. A smaller step is more accurate and costs more steps.

`acceleration`
: A callable taking the half-stepped `mechanics::Bodies` and returning a `SeriesQuantity<Acceleration>` of shape `[..., bodies, axes]`.

`AccelerationFn`
: The type of `acceleration`.

## Returns

The system after one step, a new `mechanics::Bodies`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when the step is not finite and positive.

## Practical Examples

### Example 1

A mass on a spring, {math}`a = -x` (a fixed centre pulls with a force proportional to the distance): released at {math}`x = 1` it follows {math}`\cos t`. After a time 1 the error of the position is small.

<!-- example: natsci/reference/bodies/leapfrog_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto spring = [](const mechanics::Bodies &b) { return common::SeriesQuantity<common::Acceleration>::from_si(b.position().si_value().neg()); };
  auto b = mechanics::make(mass(pluss::series::make({1.0})), length(pluss::series::make({{1.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}})));
  const auto step = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 100; ++k) b = mechanics::leapfrog(b, step, spring);
  out.writeln("x =", flat(b.position().si_value()), " cos 1 =", std::cos(1.0), " error =", flat(b.position().si_value()).front() - std::cos(1.0));
}
```

Output

```text
x = [0.54029880, 0.00000000, 0.00000000]  cos 1 = 0.54030231  error = -0.00000351
```
<!-- /example -->

### Example 2

The error falls by four when the step is halved: second order.

<!-- example: natsci/reference/bodies/leapfrog_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(10));
  const auto spring = [](const mechanics::Bodies &b) { return common::SeriesQuantity<common::Acceleration>::from_si(b.position().si_value().neg()); };
  double previous = 0.0;
  for (int n : {50, 100, 200, 400}) {
    auto b = mechanics::make(mass(pluss::series::make({1.0})), length(pluss::series::make({{1.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}})));
    const auto step = ScalarQuantity<common::Time>::from_si(1.0 / n);
    for (int k = 0; k < n; ++k) b = mechanics::leapfrog(b, step, spring);
    const double error = std::abs(flat(b.position().si_value()).front() - std::cos(1.0));
    out.writeln(n, "steps, error =", error, " ratio to the previous error =", previous > 0.0 ? previous / error : 0.0);
    previous = error;
  }
}
```

Output

```text
50 steps, error = 1.4025222603e-05  ratio to the previous error = 0.0000000000e+00
100 steps, error = 3.5061732390e-06  ratio to the previous error = 4.0001510612e+00
200 steps, error = 8.7653503456e-07  ratio to the previous error = 4.0000377632e+00
400 steps, error = 2.1913323944e-07  ratio to the previous error = 4.0000094773e+00
```
<!-- /example -->

### Example 3

Mutual gravity as the callback gives the same step as `gravity_step`.

<!-- example: natsci/reference/bodies/leapfrog_3.cpp -->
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
  const auto step = ScalarQuantity<common::Time>::from_si(0.05);
  const auto a = mechanics::leapfrog(binary, step, [&](const mechanics::Bodies &b) { return mechanics::gravity(b, unit_g); });
  const auto b = mechanics::gravity_step(binary, step, unit_g);
  out.writeln("largest difference of the positions =", flat(a.position().si_value().sub(b.position().si_value()).abs()).front());
}
```

Output

```text
largest difference of the positions = 0.000e+00
```
<!-- /example -->

### Example 4

A step that is zero, negative or not a number is rejected.

<!-- example: natsci/reference/bodies/leapfrog_4.cpp -->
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
  const auto none = [](const mechanics::Bodies &b) { return common::SeriesQuantity<common::Acceleration>::from_si(pluss::series::zeros_like(b.position().si_value())); };
  for (double h : {0.0, -0.1}) {
    try {
      mechanics::leapfrog(pair, ScalarQuantity<common::Time>::from_si(h), none);
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  }
}
```

Output

```text
natsci::mechanics::leapfrog: step must be finite and positive
natsci::mechanics::leapfrog: step must be finite and positive
```
<!-- /example -->

## See Also

- [`mechanics::gravity_step`](gravity_step.md) is this step with mutual gravity.
- [`mechanics::symplectic_step`](../variational/symplectic_step.md) is the equivalent for a Hamiltonian given as functions.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shift_to_center.html">
    <span class="label">Previous</span>
    <span class="title">shift_to_center</span>
  </a>
  <a class="next-link" href="gravity_step.html">
    <span class="label">Next</span>
    <span class="title">gravity_step</span>
  </a>
</div>
<!-- apiref:nav:end -->
