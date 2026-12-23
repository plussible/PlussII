# `mechanics::symplectic_step`

[Back to Lagrangian and Hamiltonian mechanics](../variational.md)

One leapfrog step of a Hamiltonian system, with the forces found automatically.

## Signature

```cpp
template <common::DimensionType CoordinateDimension, typename PotentialFn, typename KineticFn>
mechanics::PhaseState<CoordinateDimension> mechanics::symplectic_step(
    const mechanics::PhaseState<CoordinateDimension>& state,
    common::ScalarQuantity<common::Time> step,
    PotentialFn&& potential,
    KineticFn&& kinetic,
    common::ScalarQuantity<common::Time> time = common::ScalarQuantity<common::Time>::from_si(0.0),
    const mechanics::VariationalOptions& options = {});
```

## What It Does

Advances a state of a separable Hamiltonian {math}`H = T(p, t) + V(q, t)` by one step of the leapfrog rule: half a step in the momentum, a full step in the coordinate, half a step in the momentum. The force {math}`-\partial V / \partial q` and the velocity {math}`\partial T / \partial p` are found by automatic differentiation of the two functions you give. The rule is second order, reversible, and preserves the symplectic structure, so the energy of a long run oscillates near its true value instead of drifting. A step of zero returns the state unchanged and a negative step runs the motion backwards.

## Parameters

`state`
: The coordinates and momenta at the start of the step.

`step`
: The time step, finite. Smaller is more accurate; negative runs backwards.

`potential`
: A callable `potential(q, t)` returning the potential energy as a `SeriesQuantity<Energy>`, one value per state.

`kinetic`
: A callable `kinetic(p, t)` returning the kinetic energy as a `SeriesQuantity<Energy>`, one value per state.

`time`
: The time at the start of the step; matters only when the functions depend on `t`.

`options`
: The derivative options of [`mechanics::lagrange`](lagrange.md). With the defaults a step keeps the history of its derivatives when the state it starts from tracks a slope, so that the end of a run can be differentiated; the work and the memory then grow with the number of steps already taken. A state of plain data is stepped without history and the result is plain data too. For a plain simulation of many steps set `keep_graph` and `track_higher_order` to `false`, which gives the same states.

`CoordinateDimension`
: The dimension of the coordinates, deduced from the arguments: a length, an angle, or any other dimension.

`PotentialFn`, `KineticFn`
: The types of the two callables.

## Returns

The state after the step, a new `mechanics::PhaseState`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when the step is not finite or a callback returns a value of the wrong shape.

## Practical Examples

### Example 1

A unit spring released from {math}`q = 1`: {math}`q(t) = \cos t`. One hundred steps of 0.01 reach {math}`t = 1`.

<!-- example: natsci/reference/variational/symplectic_step_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <algorithm>
#include <vector>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using Coordinate = common::Length;  // any dimension works; a length stands for a position or an angle
  using Velocity = mechanics::CoordinateRate<Coordinate>;
  using Momentum = mechanics::CanonicalMomentum<Coordinate>;
  using Time = SeriesQuantity<common::Time>;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  // one coordinate per state: a list of numbers becomes a column of shape [n, 1]
  const auto col = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({static_cast<std::int64_t>(v.size()), 1}); };
  const auto energy = [](const pluss::Series &s) { return SeriesQuantity<common::Energy>::from_si(s); };
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &) { return energy(q.si_value().square().mul(0.5).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({1.0})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  const auto h = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 100; ++k) s = mechanics::symplectic_step(s, h, potential, kinetic);
  out.writeln("q =", flat(s.coordinate().si_value()), " cos 1 =", std::cos(1.0));
  out.writeln("p =", flat(s.momentum().si_value()), " -sin 1 =", -std::sin(1.0));
}
```

Output

```text
q = [0.54029880]  cos 1 = 0.54030231
p = [-0.84146272]  -sin 1 = -0.84147098
```
<!-- /example -->

### Example 2

The energy of the spring after many swings stays near the starting value, within the error of the step: 2000 steps of 0.01 are about 3 swings.

<!-- example: natsci/reference/variational/symplectic_step_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <algorithm>
#include <vector>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using Coordinate = common::Length;  // any dimension works; a length stands for a position or an angle
  using Velocity = mechanics::CoordinateRate<Coordinate>;
  using Momentum = mechanics::CanonicalMomentum<Coordinate>;
  using Time = SeriesQuantity<common::Time>;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  // one coordinate per state: a list of numbers becomes a column of shape [n, 1]
  const auto col = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({static_cast<std::int64_t>(v.size()), 1}); };
  const auto energy = [](const pluss::Series &s) { return SeriesQuantity<common::Energy>::from_si(s); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &) { return energy(q.si_value().square().mul(0.5).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({1.0})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  const auto h = ScalarQuantity<common::Time>::from_si(0.01);
  double worst = 0.0;
  for (int k = 0; k < 2000; ++k) {
    s = mechanics::symplectic_step(s, h, potential, kinetic);
    const double e = 0.5 * flat(s.momentum().si_value().square().add(s.coordinate().si_value().square())).front();
    worst = std::max(worst, std::abs(e - 0.5));
  }
  out.writeln("largest energy deviation over 2000 steps =", worst);
}
```

Output

```text
largest energy deviation over 2000 steps = 1.250e-05
```
<!-- /example -->

### Example 3

A negative step undoes a step: forward 0.5 then back 0.5 returns to the start.

<!-- example: natsci/reference/variational/symplectic_step_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <algorithm>
#include <vector>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using Coordinate = common::Length;  // any dimension works; a length stands for a position or an angle
  using Velocity = mechanics::CoordinateRate<Coordinate>;
  using Momentum = mechanics::CanonicalMomentum<Coordinate>;
  using Time = SeriesQuantity<common::Time>;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  // one coordinate per state: a list of numbers becomes a column of shape [n, 1]
  const auto col = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({static_cast<std::int64_t>(v.size()), 1}); };
  const auto energy = [](const pluss::Series &s) { return SeriesQuantity<common::Energy>::from_si(s); };
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &) { return energy(q.si_value().cos().neg().add(1.0).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({2.5})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  const auto there = mechanics::symplectic_step(s, ScalarQuantity<common::Time>::from_si(0.5), potential, kinetic);
  const auto back = mechanics::symplectic_step(there, ScalarQuantity<common::Time>::from_si(-0.5), potential, kinetic, ScalarQuantity<common::Time>::from_si(0.5));
  out.writeln("after +0.5: q =", flat(there.coordinate().si_value()), " back: q =", flat(back.coordinate().si_value()), " p =", flat(back.momentum().si_value()));
}
```

Output

```text
after +0.5: q = [2.4251909820]  back: q = [2.5000000000]  p = [0.0000000000]
```
<!-- /example -->

### Example 4

Many states in one call: three pendulums released at three angles, advanced together.

<!-- example: natsci/reference/variational/symplectic_step_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <algorithm>
#include <vector>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using Coordinate = common::Length;  // any dimension works; a length stands for a position or an angle
  using Velocity = mechanics::CoordinateRate<Coordinate>;
  using Momentum = mechanics::CanonicalMomentum<Coordinate>;
  using Time = SeriesQuantity<common::Time>;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  // one coordinate per state: a list of numbers becomes a column of shape [n, 1]
  const auto col = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({static_cast<std::int64_t>(v.size()), 1}); };
  const auto energy = [](const pluss::Series &s) { return SeriesQuantity<common::Energy>::from_si(s); };
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &) { return energy(q.si_value().cos().neg().add(1.0).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.1, 0.5, 1.5})), SeriesQuantity<Momentum>::from_si(col({0.0, 0.0, 0.0})));
  const auto h = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 100; ++k) s = mechanics::symplectic_step(s, h, potential, kinetic);
  out.writeln("angles after 1 s =", flat(s.coordinate().si_value()));
  out.writeln("small-angle cos(1) * q0 =", flat(pluss::series::make({0.1, 0.5, 1.5}).mul(std::cos(1.0))));
}
```

Output

```text
angles after 1 s = [0.05409, 0.27770, 1.00821]
small-angle cos(1) * q0 = [0.05403, 0.27015, 0.81045]
```
<!-- /example -->

### Example 5

A potential that depends on time: the stiffness grows as {math}`1 + t`. The time of the start of the step is passed as the fifth argument.

<!-- example: natsci/reference/variational/symplectic_step_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <algorithm>
#include <vector>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using Coordinate = common::Length;  // any dimension works; a length stands for a position or an angle
  using Velocity = mechanics::CoordinateRate<Coordinate>;
  using Momentum = mechanics::CanonicalMomentum<Coordinate>;
  using Time = SeriesQuantity<common::Time>;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  // one coordinate per state: a list of numbers becomes a column of shape [n, 1]
  const auto col = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({static_cast<std::int64_t>(v.size()), 1}); };
  const auto energy = [](const pluss::Series &s) { return SeriesQuantity<common::Energy>::from_si(s); };
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &t) { return energy(q.si_value().square().mul(t.si_value().add(1.0).unsqueeze(-1)).mul(0.5).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({1.0})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  const auto early = mechanics::symplectic_step(s, ScalarQuantity<common::Time>::from_si(0.1), potential, kinetic);
  const auto late = mechanics::symplectic_step(s, ScalarQuantity<common::Time>::from_si(0.1), potential, kinetic, ScalarQuantity<common::Time>::from_si(9.0));
  out.writeln("momentum after a step at t = 0 :", flat(early.momentum().si_value()));
  out.writeln("momentum after a step at t = 9 :", flat(late.momentum().si_value()));
}
```

Output

```text
momentum after a step at t = 0 : [-0.10473]
momentum after a step at t = 9 : [-0.97975]
```
<!-- /example -->

### Example 6

A step that is not a number is rejected.

<!-- example: natsci/reference/variational/symplectic_step_6.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <algorithm>
#include <vector>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using Coordinate = common::Length;  // any dimension works; a length stands for a position or an angle
  using Velocity = mechanics::CoordinateRate<Coordinate>;
  using Momentum = mechanics::CanonicalMomentum<Coordinate>;
  using Time = SeriesQuantity<common::Time>;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  // one coordinate per state: a list of numbers becomes a column of shape [n, 1]
  const auto col = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({static_cast<std::int64_t>(v.size()), 1}); };
  const auto energy = [](const pluss::Series &s) { return SeriesQuantity<common::Energy>::from_si(s); };
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &) { return energy(q.si_value().square().mul(0.5).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({1.0})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  try {
    mechanics::symplectic_step(s, ScalarQuantity<common::Time>::from_si(std::nan("")), potential, kinetic);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics::symplectic_step: step must be finite
```
<!-- /example -->

## See Also

- [`mechanics::hamiltonian`](hamiltonian.md) evaluates the flow and the energy.
- [`mechanics::leapfrog`](../bodies/leapfrog.md) is the same rule for bodies under a given acceleration.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hamiltonian.html">
    <span class="label">Previous</span>
    <span class="title">hamiltonian</span>
  </a>
</div>
<!-- apiref:nav:end -->
