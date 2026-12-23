# `mechanics::hamiltonian`

[Back to Lagrangian and Hamiltonian mechanics](../variational.md)

Hamilton's equations of motion for a Hamiltonian given as a function.

## Signature

```cpp
template <common::DimensionType CoordinateDimension, typename Fn>
mechanics::HamiltonianEvaluation<CoordinateDimension> mechanics::hamiltonian(
    Fn&& fn,
    const mechanics::PhaseState<CoordinateDimension>& state,
    common::ScalarQuantity<common::Time> time = common::ScalarQuantity<common::Time>::from_si(0.0),
    const mechanics::VariationalOptions& options = {});
```

## What It Does

Given the Hamiltonian {math}`H(q, p, t)` as a function, finds by automatic differentiation the rates of the state: {math}`\dot q = \partial H / \partial p` and {math}`\dot p = -\partial H / \partial q`. It also returns the value of {math}`H`, which is the energy when the Hamiltonian does not depend on time and is the quantity to watch while a motion is integrated.

`mechanics::HamiltonianEvaluation<CoordinateDimension>` with fields:

| Field | Type | Meaning |
|---|---|---|
| `value` | `SeriesQuantity<Energy>` | The Hamiltonian, one value per state. |
| `flow` | `mechanics::PhaseRate<CoordinateDimension>` | The rates of the state: `flow.coordinate` is {math}`\dot q` and `flow.momentum` is {math}`\dot p`. |

## Parameters

`fn`
: A callable `fn(q, p, t)` taking a `SeriesQuantity<CoordinateDimension>`, a `SeriesQuantity<mechanics::CanonicalMomentum<CoordinateDimension>>` and a `SeriesQuantity<Time>`, and returning a `SeriesQuantity<Energy>` with one value per state (sum over the last axis).

`state`
: The coordinates and momenta, from [`mechanics::make_phase`](make_phase.md).

`time`
: The time at which the Hamiltonian is evaluated; matters only when `fn` depends on `t`.

`options`
: The derivative options of [`mechanics::lagrange`](lagrange.md).

`CoordinateDimension`
: The dimension of the coordinates, deduced from the arguments: a length, an angle, or any other dimension.

`Fn`
: The type of the callable.

## Returns

A `mechanics::HamiltonianEvaluation`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when the callback returns a value that is neither a single number nor one entry per state (the shape of the batch of states). A single number is accepted: the flow is then that of the total energy of the batch.

## Practical Examples

### Example 1

A spring with {math}`m = 2` and {math}`k = 8`, at {math}`q = 0.5` with momentum 1: {math}`\dot q = p/m = 0.5`, {math}`\dot p = -k q = -4`, and {math}`H = p^2/(2m) + kq^2/2 = 0.25 + 1 = 1.25`.

<!-- example: natsci/reference/variational/hamiltonian_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto spring = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Momentum> &p, const Time &) {
    return energy(p.si_value().square().mul(0.25).add(q.si_value().square().mul(4.0)).sum(-1, false));
  };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Momentum>::from_si(col({1.0})));
  const auto h = mechanics::hamiltonian(spring, s);
  out.writeln("H =", flat(h.value.si_value()), " dq/dt =", flat(h.flow.coordinate.si_value()), " dp/dt =", flat(h.flow.momentum.si_value()));
}
```

Output

```text
H = [1.2500]  dq/dt = [0.5000]  dp/dt = [-4.0000]
```
<!-- /example -->

### Example 2

A pendulum, {math}`H = p^2/2 + 1 - \cos q`, at three angles: {math}`\dot p = -\sin q`.

<!-- example: natsci/reference/variational/hamiltonian_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto pendulum = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Momentum> &p, const Time &) {
    return energy(p.si_value().square().mul(0.5).add(q.si_value().cos().neg().add(1.0)).sum(-1, false));
  };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.3, 1.0, 2.5})), SeriesQuantity<Momentum>::from_si(col({0.0, 0.5, 1.0})));
  const auto h = mechanics::hamiltonian(pendulum, s);
  out.writeln("H       =", flat(h.value.si_value()));
  out.writeln("dp/dt   =", flat(h.flow.momentum.si_value()));
  out.writeln("-sin q  =", flat(pluss::series::make({0.3, 1.0, 2.5}).sin().neg()));
}
```

Output

```text
H       = [0.044664, 0.584698, 2.301144]
dp/dt   = [-0.295520, -0.841471, -0.598472]
-sin q  = [-0.295520, -0.841471, -0.598472]
```
<!-- /example -->

### Example 3

Two coordinates: a planet, {math}`H = \tfrac12 |p|^2 - 1/|q|`. At {math}`q = (1, 0)` with {math}`p = (0, 1)`, {math}`H = -0.5`, {math}`\dot q = (0, 1)` and {math}`\dot p = (-1, 0)`.

<!-- example: natsci/reference/variational/hamiltonian_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto kepler = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Momentum> &p, const Time &) {
    return energy(p.si_value().square().sum(-1, false).mul(0.5).sub(q.si_value().square().sum(-1, false).sqrt().reciprocal()));
  };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(pluss::series::make({{1.0, 0.0}})), SeriesQuantity<Momentum>::from_si(pluss::series::make({{0.0, 1.0}})));
  const auto h = mechanics::hamiltonian(kepler, s);
  out.writeln("H =", flat(h.value.si_value()), " dq/dt =", flat(h.flow.coordinate.si_value()), " dp/dt =", flat(h.flow.momentum.si_value()));
}
```

Output

```text
H = [-0.500000]  dq/dt = [0.000000, 1.000000]  dp/dt = [-1.000000, -0.000000]
```
<!-- /example -->

### Example 4

A Hamiltonian that depends on time, {math}`H = p^2/2 + (1 + t) q^2/2`, at {math}`t = 3`: {math}`\dot p = -4 q`.

<!-- example: natsci/reference/variational/hamiltonian_4.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto softspring = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Momentum> &p, const Time &t) {
    return energy(p.si_value().square().mul(0.5).add(q.si_value().square().mul(t.si_value().add(1.0).unsqueeze(-1)).mul(0.5)).sum(-1, false));
  };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  const auto h = mechanics::hamiltonian(softspring, s, ScalarQuantity<common::Time>::from_si(3.0));
  out.writeln("dp/dt =", flat(h.flow.momentum.si_value()), " (-4 q = -2)");
}
```

Output

```text
dp/dt = [-2.000000]  (-4 q = -2)
```
<!-- /example -->

### Example 5

A Hamiltonian that returns two numbers for a batch of three states is rejected.

<!-- example: natsci/reference/variational/hamiltonian_5.cpp -->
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
  const auto total = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Momentum> &p, const Time &) {
    return energy(p.si_value().square().add(q.si_value().square()).sum(1, false).slice(0, 0, 2, 1));
  };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.1, 0.2, 0.3})), SeriesQuantity<Momentum>::from_si(col({0.0, 0.0, 0.0})));
  try {
    mechanics::hamiltonian(total, s);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics::hamiltonian: callback output must be scalar or have the state batch shape
```
<!-- /example -->

## See Also

- [`mechanics::symplectic_step`](symplectic_step.md) integrates the motion.
- [`mechanics::lagrange`](lagrange.md) starts from the Lagrangian instead.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lagrange.html">
    <span class="label">Previous</span>
    <span class="title">lagrange</span>
  </a>
  <a class="next-link" href="symplectic_step.html">
    <span class="label">Next</span>
    <span class="title">symplectic_step</span>
  </a>
</div>
<!-- apiref:nav:end -->
