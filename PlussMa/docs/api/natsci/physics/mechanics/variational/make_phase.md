# `mechanics::make_phase`

[Back to Lagrangian and Hamiltonian mechanics](../variational.md)

A state described by generalized coordinates and their conjugate momenta.

## Signature

```cpp
template <common::DimensionType CoordinateDimension>
mechanics::PhaseState<CoordinateDimension> mechanics::make_phase(
    const common::SeriesQuantity<CoordinateDimension>& coordinate,
    const common::SeriesQuantity<mechanics::CanonicalMomentum<CoordinateDimension>>& momentum);
```

## What It Does

Pairs generalized coordinates with their conjugate momenta: the state a Hamiltonian describes. The last axis is the degrees of freedom of one system; leading axes are a batch of independent states.

`mechanics::PhaseState<CoordinateDimension>` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `coordinate()` | `SeriesQuantity<CoordinateDimension>` | The generalized coordinates, shape `[..., dof]`. |
| `momentum()` | `SeriesQuantity<mechanics::CanonicalMomentum<CoordinateDimension>>` | The conjugate momenta, the same shape. |
| `dof()` | `std::int64_t` | The number of coordinates of one state (the last axis). |
| `batch_shape()` | `std::vector<std::int64_t>` | The leading axes: how many independent states. |

## Parameters

`coordinate`
: The coordinates, shape `[..., dof]`, a floating-point real series.

`momentum`
: The conjugate momenta, the same shape, dtype and platform.

`CoordinateDimension`
: The dimension of the coordinates, deduced from the arguments: a length, an angle, or any other dimension.

## Returns

A `mechanics::PhaseState`.

## Errors

Raises `pluss::Error` (message beginning `natsci::mechanics::`) when a value is not a real floating-point series, the coordinate has no axis, or the two shapes, dtypes or platforms differ.

## Practical Examples

### Example 1

One oscillator at {math}`q = 1` with zero momentum.

<!-- example: natsci/reference/variational/make_phase_1.cpp -->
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
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({1.0})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  out.writeln("dof =", s.dof(), " batch shape =", s.batch_shape(), " coordinate =", flat(s.coordinate().si_value()), " momentum =", flat(s.momentum().si_value()));
}
```

Output

```text
dof = 1  batch shape = [1]  coordinate = [1.0]  momentum = [0.0]
```
<!-- /example -->

### Example 2

Four oscillators released from different positions: batch shape `[4]`.

<!-- example: natsci/reference/variational/make_phase_2.cpp -->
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
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.5, 1.0, 1.5, 2.0})), SeriesQuantity<Momentum>::from_si(col({0.0, 0.0, 0.0, 0.0})));
  out.writeln("dof =", s.dof(), " batch shape =", s.batch_shape());
}
```

Output

```text
dof = 1  batch shape = [4]
```
<!-- /example -->

### Example 3

A body in a plane has two coordinates and two momenta.

<!-- example: natsci/reference/variational/make_phase_3.cpp -->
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
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(pluss::series::make({{1.0, 0.0}})), SeriesQuantity<Momentum>::from_si(pluss::series::make({{0.0, 1.0}})));
  out.writeln("dof =", s.dof(), " batch shape =", s.batch_shape());
}
```

Output

```text
dof = 2  batch shape = [1]
```
<!-- /example -->

### Example 4

A momentum with a different shape from the coordinate is rejected.

<!-- example: natsci/reference/variational/make_phase_4.cpp -->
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
    mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.1, 0.2})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::mechanics::make_phase: momentum shape must match coordinate shape
```
<!-- /example -->

## See Also

- [`mechanics::hamiltonian`](hamiltonian.md) and [`mechanics::symplectic_step`](symplectic_step.md) use it.
- [`mechanics::make_tangent`](make_tangent.md) is the state with velocities in place of momenta.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make_tangent.html">
    <span class="label">Previous</span>
    <span class="title">make_tangent</span>
  </a>
  <a class="next-link" href="lagrange.html">
    <span class="label">Next</span>
    <span class="title">lagrange</span>
  </a>
</div>
<!-- apiref:nav:end -->
