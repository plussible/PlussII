# `mechanics::total_energy`

[Back to Gravitating bodies](../bodies.md)

The total energy, kinetic plus potential, of each system.

## Signature

```cpp
common::SeriesQuantity<common::Energy> mechanics::total_energy(
    const mechanics::Bodies& bodies,
    common::ScalarQuantity<common::GravitationalConstant> constant = codata2022 value,
    common::ScalarQuantity<common::Length> softening = common::ScalarQuantity<common::Length>::from_si(0.0));
```

## What It Does

The sum of [`mechanics::total_kinetic`](total_kinetic.md) and [`mechanics::potential_energy`](potential_energy.md), with the same constant and softening in both. It is constant along any motion of the system, so its change over a run measures the error of an integration.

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

The circular binary: kinetic energy 0.5, potential energy -1, total -0.5, which is {math}`-G m_1 m_2 / (2 r)`.

<!-- example: natsci/reference/bodies/total_energy_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("kinetic =", flat(mechanics::total_kinetic(binary).si_value()), " potential =", flat(mechanics::potential_energy(binary, unit_g).si_value()), " total =", flat(mechanics::total_energy(binary, unit_g).si_value()));
}
```

Output

```text
kinetic = [0.500000]  potential = [-1.000000]  total = [-0.500000]
```
<!-- /example -->

### Example 2

Energy along a run: the change of the total over a whole orbit of the binary for three step sizes.

<!-- example: natsci/reference/bodies/total_energy_2.cpp -->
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
  const double period = 2.0 * std::numbers::pi / std::sqrt(2.0);
  for (int n : {100, 200, 400}) {
    auto b = binary;
    const auto step = ScalarQuantity<common::Time>::from_si(period / n);
    for (int k = 0; k < n; ++k) b = mechanics::gravity_step(b, step, unit_g);
    out.writeln(n, "steps, energy change =", flat(mechanics::total_energy(b, unit_g).si_value().sub(mechanics::total_energy(binary, unit_g).si_value())));
  }
}
```

Output

```text
100 steps, energy change = [5.192e-13]
200 steps, energy change = [6.661e-16]
400 steps, energy change = [3.331e-16]
```
<!-- /example -->

### Example 3

The same system in SI units with the CODATA constant: the Earth and the Moon, about {math}`-7.6 \times 10^{28}` J of potential energy.

<!-- example: natsci/reference/bodies/total_energy_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto b = mechanics::make(mass(pluss::series::make({5.972e24, 7.342e22})), length(pluss::series::make({{0.0, 0.0, 0.0}, {3.844e8, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}, {0.0, 1022.0, 0.0}})));
  out.writeln("potential =", flat(mechanics::potential_energy(b).si_value()), " total =", flat(mechanics::total_energy(b).si_value()));
}
```

Output

```text
potential = [-7.613e+28]  total = [-3.779e+28]
```
<!-- /example -->

## See Also

- [`mechanics::gravity_step`](gravity_step.md) conserves it to the accuracy of the step.
- [`mechanics::angular_momentum`](angular_momentum.md) is the other constant of the motion.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="potential_energy.html">
    <span class="label">Previous</span>
    <span class="title">potential_energy</span>
  </a>
  <a class="next-link" href="angular_momentum.html">
    <span class="label">Next</span>
    <span class="title">angular_momentum</span>
  </a>
</div>
<!-- apiref:nav:end -->
