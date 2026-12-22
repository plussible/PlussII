# `mechanics::make_tangent`

[Back to Lagrangian and Hamiltonian mechanics](../variational.md)

A state described by generalized coordinates and their velocities.

## Signature

```cpp
template <common::DimensionType CoordinateDimension>
mechanics::TangentState<CoordinateDimension> mechanics::make_tangent(
    const common::SeriesQuantity<CoordinateDimension>& coordinate,
    const common::SeriesQuantity<mechanics::CoordinateRate<CoordinateDimension>>& velocity);
```

## What It Does

Pairs generalized coordinates with their velocities: the state a Lagrangian describes. The last axis of both is the coordinates of one system (the degrees of freedom); leading axes are a batch of independent states, so thousands of pendulums or springs go through [`mechanics::lagrange`](lagrange.md) in one call.

`mechanics::TangentState<CoordinateDimension>` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `coordinate()` | `SeriesQuantity<CoordinateDimension>` | The generalized coordinates, shape `[..., dof]`. |
| `velocity()` | `SeriesQuantity<mechanics::CoordinateRate<CoordinateDimension>>` | Their rates of change, the same shape. |
| `dof()` | `std::int64_t` | The number of coordinates of one state (the last axis). |
| `batch_shape()` | `std::vector<std::int64_t>` | The leading axes: how many independent states. |

## Parameters

`coordinate`
: The coordinates, shape `[..., dof]`, a floating-point real series.

`velocity`
: Their rates of change, the same shape, dtype and platform.

`CoordinateDimension`
: The dimension of the coordinates, deduced from the arguments: a length, an angle, or any other dimension.

## Returns

A `mechanics::TangentState`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when a value is not a real floating-point series, the coordinate has no axis, or the two shapes, dtypes or platforms differ.

## Practical Examples

### Example 1

One pendulum: an angle of 0.3 rad moving at 0.1 rad/s.

<!-- example: natsci/reference/variational/make_tangent_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.3})), SeriesQuantity<Velocity>::from_si(col({0.1})));
  out.writeln("dof =", s.dof(), " batch shape =", s.batch_shape(), " coordinate =", flat(s.coordinate().si_value()), " velocity =", flat(s.velocity().si_value()));
}
```

Output

```text
dof = 1  batch shape = [1]  coordinate = [0.3]  velocity = [0.1]
```
<!-- /example -->

### Example 2

Three pendulums at once: the batch shape is `[3]` and every pendulum has one coordinate.

<!-- example: natsci/reference/variational/make_tangent_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.1, 0.2, 0.3})), SeriesQuantity<Velocity>::from_si(col({0.0, 0.0, 0.0})));
  out.writeln("dof =", s.dof(), " batch shape =", s.batch_shape());
}
```

Output

```text
dof = 1  batch shape = [3]
```
<!-- /example -->

### Example 3

A planar system with two coordinates, and two such systems: shape `[2, 2]`, batch `[2]`.

<!-- example: natsci/reference/variational/make_tangent_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto q = pluss::series::make({{1.0, 0.0}, {2.0, 0.0}});
  const auto v = pluss::series::make({{0.0, 1.0}, {0.0, 0.5}});
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(q), SeriesQuantity<Velocity>::from_si(v));
  out.writeln("dof =", s.dof(), " batch shape =", s.batch_shape());
}
```

Output

```text
dof = 2  batch shape = [2]
```
<!-- /example -->

### Example 4

Coordinates and velocities of different shapes are rejected.

<!-- example: natsci/reference/variational/make_tangent_4.cpp -->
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
  try {
    mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.1, 0.2})), SeriesQuantity<Velocity>::from_si(col({0.0, 0.0, 0.0})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics::make_tangent: velocity shape must match coordinate shape
```
<!-- /example -->

## See Also

- [`mechanics::lagrange`](lagrange.md) evaluates a Lagrangian on it.
- [`mechanics::make_phase`](make_phase.md) is the state with momenta in place of velocities.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="make_phase.html">
    <span class="label">Next</span>
    <span class="title">make_phase</span>
  </a>
</div>
<!-- apiref:nav:end -->
