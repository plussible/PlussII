# `mechanics::lagrange`

[Back to Lagrangian and Hamiltonian mechanics](../variational.md)

The momentum, mass matrix and equations of motion that follow from a Lagrangian.

## Signature

```cpp
template <common::DimensionType CoordinateDimension, typename Fn>
mechanics::LagrangeEvaluation<CoordinateDimension> mechanics::lagrange(
    Fn&& fn,
    const mechanics::TangentState<CoordinateDimension>& state,
    common::ScalarQuantity<common::Time> time = common::ScalarQuantity<common::Time>::from_si(0.0),
    const mechanics::VariationalOptions& options = {});
```

## What It Does

Given the Lagrangian {math}`L(q, \dot q, t)` as a function, finds by automatic differentiation the momentum {math}`p = \partial L / \partial \dot q`, the mass matrix {math}`M = \partial^2 L / \partial \dot q^2`, and the accelerations from the Euler-Lagrange equation {math}`M \ddot q = \partial L / \partial q - (\partial^2 L / \partial \dot q\, \partial q)\, \dot q - \partial^2 L / \partial \dot q\, \partial t`. You write the energy-like function once and never differentiate by hand; the accelerations feed any time integrator.

`mechanics::LagrangeEvaluation<CoordinateDimension>` with fields:

| Field | Type | Meaning |
|---|---|---|
| `value` | `SeriesQuantity<Energy>` | The Lagrangian, one value per state. |
| `momentum` | `SeriesQuantity<mechanics::CanonicalMomentum<CoordinateDimension>>` | The conjugate momentum, shape `[..., dof]`. |
| `mass` | `SeriesQuantity<mechanics::GeneralizedMass<CoordinateDimension>>` | The mass matrix, shape `[..., dof, dof]`. |
| `flow` | `mechanics::TangentRate<CoordinateDimension>` | The rates of the state: `flow.coordinate` is the velocity and `flow.velocity` the acceleration. |

## Parameters

`fn`
: A callable `fn(q, v, t)` taking a `SeriesQuantity<CoordinateDimension>`, a `SeriesQuantity<mechanics::CoordinateRate<CoordinateDimension>>` and a `SeriesQuantity<Time>`, and returning a `SeriesQuantity<Energy>` with one value per state (sum over the last axis).

`state`
: The coordinates and velocities, from [`mechanics::make_tangent`](make_tangent.md).

`time`
: The time at which the Lagrangian is evaluated; matters only when `fn` depends on `t`.

`options`
: `mechanics::VariationalOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `track_higher_order` | `bool` | `true` | Keeps the history of the derivatives so the results can be differentiated again, for sensitivities of a whole run; it applies when the state tracks a slope, and plain data never builds one. Set `false` for one-shot output from a tracked state. |
| `keep_graph` | `bool` | `true` | Keeps the computation graph of the results when the state tracks a slope. Set `false`, together with `track_higher_order`, to release memory in a long run from a tracked state. |

`CoordinateDimension`
: The dimension of the coordinates, deduced from the arguments: a length, an angle, or any other dimension.

`Fn`
: The type of the callable.

## Returns

A `mechanics::LagrangeEvaluation`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when the callback returns a value of the wrong shape, or the mass matrix is singular (a Lagrangian that is not quadratic in the velocities, or has no velocity dependence).

## Practical Examples

### Example 1

A spring with {math}`m = 2` and {math}`k = 8`, at {math}`q = 0.5` moving at 1: {math}`L = 0`, the momentum is {math}`m v = 2`, the mass is 2 and the acceleration is {math}`-k q / m = -2`.

<!-- example: natsci/reference/variational/lagrange_1.cpp -->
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
  const auto spring = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Velocity> &v, const Time &) {
    return energy(v.si_value().square().add(q.si_value().square().mul(-4.0)).sum(-1, false));
  };
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Velocity>::from_si(col({1.0})));
  const auto r = mechanics::lagrange(spring, s);
  out.writeln("L =", flat(r.value.si_value()), " momentum =", flat(r.momentum.si_value()), " mass =", flat(r.mass.si_value()), " acceleration =", flat(r.flow.velocity.si_value()));
}
```

Output

```text
L = [0.0000]  momentum = [2.0000]  mass = [2.0000]  acceleration = [-2.0000]
```
<!-- /example -->

### Example 2

A pendulum of unit length and mass in unit gravity, {math}`L = \tfrac12 \dot q^2 + \cos q`, at three angles: the acceleration is {math}`-\sin q` for all of them at once.

<!-- example: natsci/reference/variational/lagrange_2.cpp -->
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
  const auto pendulum = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Velocity> &v, const Time &) {
    return energy(v.si_value().square().mul(0.5).add(q.si_value().cos()).sum(-1, false));
  };
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.3, 1.0, 2.5})), SeriesQuantity<Velocity>::from_si(col({0.0, 0.0, 0.0})));
  const auto r = mechanics::lagrange(pendulum, s);
  out.writeln("acceleration =", flat(r.flow.velocity.si_value()));
  out.writeln("-sin q       =", flat(pluss::series::make({0.3, 1.0, 2.5}).sin().neg()));
}
```

Output

```text
acceleration = [-0.295520, -0.841471, -0.598472]
-sin q       = [-0.295520, -0.841471, -0.598472]
```
<!-- /example -->

### Example 3

A time-dependent Lagrangian: a spring whose stiffness grows with time, {math}`L = \tfrac12 \dot q^2 - \tfrac12 (1 + t) q^2`, evaluated at {math}`t = 2`: the acceleration is {math}`-3 q`.

<!-- example: natsci/reference/variational/lagrange_3.cpp -->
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
  const auto softspring = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Velocity> &v, const Time &t) {
    return energy(v.si_value().square().mul(0.5).sub(q.si_value().square().mul(t.si_value().add(1.0).unsqueeze(-1)).mul(0.5)).sum(-1, false));
  };
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Velocity>::from_si(col({0.0})));
  const auto r = mechanics::lagrange(softspring, s, ScalarQuantity<common::Time>::from_si(2.0));
  out.writeln("acceleration =", flat(r.flow.velocity.si_value()), " (-3 q = -1.5)");
}
```

Output

```text
acceleration = [-1.500000]  (-3 q = -1.5)
```
<!-- /example -->

### Example 4

Two coordinates: a planet in the plane under the inverse-square pull, {math}`L = \tfrac12 |\dot q|^2 + 1/|q|`. At {math}`q = (1, 0)` the acceleration is {math}`(-1, 0)` and the mass matrix is the identity.

<!-- example: natsci/reference/variational/lagrange_4.cpp -->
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
  const auto kepler = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Velocity> &v, const Time &) {
    return energy(v.si_value().square().sum(-1, false).mul(0.5).add(q.si_value().square().sum(-1, false).sqrt().reciprocal()));
  };
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(pluss::series::make({{1.0, 0.0}})), SeriesQuantity<Velocity>::from_si(pluss::series::make({{0.0, 1.0}})));
  const auto r = mechanics::lagrange(kepler, s);
  out.writeln("acceleration =", flat(r.flow.velocity.si_value()), " mass matrix =", flat(r.mass.si_value()), " shape =", r.mass.si_value().sizes());
}
```

Output

```text
acceleration = [-1.000000, -0.000000]  mass matrix = [1.000000, 0.000000, 0.000000, 1.000000]  shape = [1, 2, 2]
```
<!-- /example -->

### Example 5

Options: for one-shot output the derivative history can be dropped; the numbers are the same.

<!-- example: natsci/reference/variational/lagrange_5.cpp -->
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
  const auto spring = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Velocity> &v, const Time &) {
    return energy(v.si_value().square().add(q.si_value().square().mul(-4.0)).sum(-1, false));
  };
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Velocity>::from_si(col({1.0})));
  mechanics::VariationalOptions lean;
  lean.track_higher_order = false;
  lean.keep_graph = false;
  const auto a = mechanics::lagrange(spring, s);
  const auto b = mechanics::lagrange(spring, s, ScalarQuantity<common::Time>::from_si(0.0), lean);
  out.writeln("default =", flat(a.flow.velocity.si_value()), " lean =", flat(b.flow.velocity.si_value()));
}
```

Output

```text
default = [-2.000000]  lean = [-2.000000]
```
<!-- /example -->

### Example 6

A Lagrangian that is linear in the velocity has no mass, so the equation of motion cannot be solved.

<!-- example: natsci/reference/variational/lagrange_6.cpp -->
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
  const auto linear = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Velocity> &v, const Time &) {
    return energy(v.si_value().mul(q.si_value()).sum(-1, false));
  };
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Velocity>::from_si(col({1.0})));
  try {
    mechanics::lagrange(linear, s);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
subsp::math::linalg::inverse: LU factorization failed
```
<!-- /example -->

## See Also

- [`mechanics::hamiltonian`](hamiltonian.md) is the same motion from the Hamiltonian.
- [`mechanics::make_tangent`](make_tangent.md) builds the state.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make_phase.html">
    <span class="label">Previous</span>
    <span class="title">make_phase</span>
  </a>
  <a class="next-link" href="hamiltonian.html">
    <span class="label">Next</span>
    <span class="title">hamiltonian</span>
  </a>
</div>
<!-- apiref:nav:end -->
