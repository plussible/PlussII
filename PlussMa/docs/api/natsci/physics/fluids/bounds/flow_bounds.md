# `fluids::flow_bounds`

[Back to Flow boundary conditions](../bounds.md)

The rules of every face of a box grid.

## Signature

```cpp
fluids::FlowBounds fluids::flow_bounds(
    const spatial::BoxGrid& grid,
    std::vector<fluids::FlowBound> rules);

fluids::FlowBounds fluids::flow_bounds(
    const spatial::BoxGrid& grid,
    std::initializer_list<fluids::FlowBound> rules);
```

## What It Does

Collects one rule for every face of a box grid (two per axis: four in two dimensions, six in three), in any order, and checks that none is missing or doubled. Every function that takes a `spatial::BoxGrid` takes the result.

`fluids::FlowBounds` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `at(axis, side)` | `fluids::FlowBound` | The rule of one face. |
| `dim()` | `std::int64_t` | The number of axes. |
| `zeroed()` | `fluids::FlowBounds` | The same rules with every given velocity and pressure set to zero: the homogeneous problem of the same box. |

## Parameters

`grid`
: The `spatial::BoxGrid` the rules belong to.

`rules`
: One `fluids::FlowBound` for every face, from [`fluids::no_slip`](no_slip.md), [`fluids::free_slip`](free_slip.md), [`fluids::inlet`](inlet.md) and [`fluids::outlet`](outlet.md), as a braced list or a vector.

## Returns

A `fluids::FlowBounds`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the number of rules is not exactly the number of faces, a face has two rules or none, or a rule names a face the grid does not have.

## Practical Examples

### Example 1

A channel in a braced list, in an order that mixes the faces: the rules are read back by face.

<!-- example: natsci/reference/bounds/flow_bounds_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  const auto length = [](double v) { return ScalarQuantity<common::Length>::from_si(v); };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto zero_field = [](std::int64_t nx, std::int64_t ny) { return pluss::series::zeros({nx, ny}, pluss::ScalarType::Float64); };
  out.print_defaults(PrintOptions{}.fixed(1));

  const auto kind_name = [](fluids::FlowKind k) { return k == fluids::FlowKind::NoSlip ? "no slip" : k == fluids::FlowKind::FreeSlip ? "free slip" : k == fluids::FlowKind::Inlet ? "inlet" : "outlet"; };
  const auto grid = spatial::make_box_grid({8, 8}, {length(0.125), length(0.125)});
  const auto stream = pair(pluss::series::ones({8}, pluss::ScalarType::Float64), pluss::series::zeros({8}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(high(1)), fluids::outlet(high(0)), fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(stream)), fluids::no_slip(low(1))});
  out.writeln("dim =", bounds.dim());
  for (std::int64_t axis = 0; axis < 2; ++axis)
    for (const auto side : {spatial::Side::Low, spatial::Side::High})
      out.writeln("axis", axis, side == spatial::Side::Low ? "low :" : "high:", kind_name(bounds.at(axis, side).kind()));
}
```

Output

```text
dim = 2
axis 0 low : inlet
axis 0 high: outlet
axis 1 low : no slip
axis 1 high: no slip
```
<!-- /example -->

### Example 2

The same rules from a vector, built in a loop over the faces.

<!-- example: natsci/reference/bounds/flow_bounds_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  const auto length = [](double v) { return ScalarQuantity<common::Length>::from_si(v); };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto zero_field = [](std::int64_t nx, std::int64_t ny) { return pluss::series::zeros({nx, ny}, pluss::ScalarType::Float64); };
  out.print_defaults(PrintOptions{}.fixed(1));

  const auto kind_name = [](fluids::FlowKind k) { return k == fluids::FlowKind::NoSlip ? "no slip" : k == fluids::FlowKind::FreeSlip ? "free slip" : k == fluids::FlowKind::Inlet ? "inlet" : "outlet"; };
  const auto grid = spatial::make_box_grid({6, 6, 6}, {length(0.1), length(0.1), length(0.1)});
  std::vector<fluids::FlowBound> rules;
  for (std::int64_t axis = 0; axis < 3; ++axis) {
    rules.push_back(fluids::no_slip(low(axis)));
    rules.push_back(fluids::free_slip(high(axis)));
  }
  const auto bounds = fluids::flow_bounds(grid, rules);
  out.writeln("dim =", bounds.dim(), " faces =", rules.size(), " last rule:", kind_name(bounds.at(2, spatial::Side::High).kind()));
}
```

Output

```text
dim = 3  faces = 6  last rule: free slip
```
<!-- /example -->

### Example 3

`zeroed` keeps the kinds and drops the given values: the lid of a cavity becomes a fixed wall, which is the homogeneous problem.

<!-- example: natsci/reference/bounds/flow_bounds_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  const auto length = [](double v) { return ScalarQuantity<common::Length>::from_si(v); };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto zero_field = [](std::int64_t nx, std::int64_t ny) { return pluss::series::zeros({nx, ny}, pluss::ScalarType::Float64); };
  out.print_defaults(PrintOptions{}.fixed(3));

  // a closed square cavity of 16 by 16 cells
  const std::int64_t n = 16;
  const auto grid = spatial::make_box_grid({n, n}, {length(1.0 / n), length(1.0 / n)});
  const auto lid = pair(pluss::series::ones({n}, pluss::ScalarType::Float64), pluss::series::zeros({n}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1), SeriesQuantity<common::Speed>::from_si(lid))});
  const auto still = bounds.zeroed();
  out.writeln("kind of the lid before =", bounds.at(1, spatial::Side::High).kind() == fluids::FlowKind::NoSlip, " after =", still.at(1, spatial::Side::High).kind() == fluids::FlowKind::NoSlip);
  const auto probe = SeriesQuantity<common::Speed>::from_si(pluss::series::zeros({2, n, n}, pluss::ScalarType::Float64));
  const auto st = fluids::make_state(probe, SeriesQuantity<common::Pressure>::from_si(zero_field(n, n)), grid);
  const auto a = fluids::mom_rate(st, grid, bounds, density, ScalarQuantity<fluids::KinematicViscosity>::from_si(0.05)).si_value();
  const auto b = fluids::mom_rate(st, grid, still, density, ScalarQuantity<fluids::KinematicViscosity>::from_si(0.05)).si_value();
  out.writeln("largest acceleration with the lid =", flat(a.abs().amax())[0], " without =", flat(b.abs().amax())[0]);
}
```

Output

```text
kind of the lid before = true  after = true
largest acceleration with the lid = 25.600  without = 0.000
```
<!-- /example -->

### Example 4

Three rules for four faces are rejected.

<!-- example: natsci/reference/bounds/flow_bounds_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  const auto length = [](double v) { return ScalarQuantity<common::Length>::from_si(v); };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto zero_field = [](std::int64_t nx, std::int64_t ny) { return pluss::series::zeros({nx, ny}, pluss::ScalarType::Float64); };
  const auto grid = spatial::make_box_grid({8, 8}, {length(0.125), length(0.125)});
  try {
    fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1))});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(low(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1))});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::flow_bounds: expected exactly one rule per face
natsci::fluids::flow_bounds: duplicate face rule
```
<!-- /example -->

## See Also

- [`fluids::no_slip`](no_slip.md), [`fluids::free_slip`](free_slip.md), [`fluids::inlet`](inlet.md), [`fluids::outlet`](outlet.md) make the rules.
- [`fluids::advance`](../flow/advance.md) takes the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="outlet.html">
    <span class="label">Previous</span>
    <span class="title">outlet</span>
  </a>
</div>
<!-- apiref:nav:end -->
