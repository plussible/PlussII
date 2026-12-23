# `fluids::no_slip`

[Back to Flow boundary conditions](../bounds.md)

A wall where the fluid sticks.

## Signature

```cpp
fluids::FlowBound fluids::no_slip(spatial::Face face);

fluids::FlowBound fluids::no_slip(
    spatial::Face face,
    const common::SeriesQuantity<common::Speed>& velocity);
```

## What It Does

The condition of a solid wall: the fluid at the wall moves with the wall, so it is at rest at a fixed wall and carries the wall velocity at a moving one. Without `velocity` the wall is at rest; with it the wall slides at that velocity, as the lid of a cavity does. Collect the rules of the four or six faces with [`fluids::flow_bounds`](flow_bounds.md).

`fluids::FlowBound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `fluids::FlowKind` | `NoSlip`, `FreeSlip`, `Inlet` or `Outlet`. |
| `zeroed()` | `fluids::FlowBound` | The same rule with its velocity and pressure values set to zero. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`velocity`
: The velocity of the face, a `SeriesQuantity<Speed>` of shape `[components, face cells]`, with the cells of the face along the remaining axis.

## Returns

A `fluids::FlowBound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the velocity is used on a grid whose face it does not fit (reported when the bounds are used).

## Practical Examples

### Example 1

A fixed wall at the bottom of the box: the rule knows its face and its kind.

<!-- example: natsci/reference/bounds/no_slip_1.cpp -->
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
  const auto rule = fluids::no_slip(low(1));
  out.writeln("axis =", rule.face().axis, " low side =", rule.face().side == spatial::Side::Low, " no slip =", rule.kind() == fluids::FlowKind::NoSlip);
}
```

Output

```text
axis = 1  low side = true  no slip = true
```
<!-- /example -->

### Example 2

A lid-driven cavity: the top wall slides at 1 m/s, the others are fixed. After 0.04 s of flow the top row, whose centres are half a cell from the lid, has picked up about half of the lid velocity, and the bottom row has none to within 0.01.

<!-- example: natsci/reference/bounds/no_slip_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto nu = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.05);
  // a closed square cavity of 16 by 16 cells
  const std::int64_t n = 16;
  const auto grid = spatial::make_box_grid({n, n}, {length(1.0 / n), length(1.0 / n)});
  const auto lid = pair(pluss::series::ones({n}, pluss::ScalarType::Float64), pluss::series::zeros({n}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1), SeriesQuantity<common::Speed>::from_si(lid))});
  auto st = fluids::make_state(SeriesQuantity<common::Speed>::from_si(pluss::series::zeros({2, n, n}, pluss::ScalarType::Float64)), SeriesQuantity<common::Pressure>::from_si(zero_field(n, n)), grid);
  fluids::StepOptions options;
  options.projection.poisson.solve.max_iterations = 400;
  for (int k = 0; k < 80; ++k) st = fluids::advance(st, grid, bounds, density, nu, seconds(0.0005 * k), seconds(0.0005), options).state;
  const auto ux = st.velocity().si_value().select(0, 0);
  out.writeln("x velocity, top row (middle column) =", flat(ux.select(0, 8).select(0, n - 1)), " bottom row =", flat(ux.select(0, 8).select(0, 0)));
  out.writeln("x velocity down the middle column =", flat(ux.select(0, 8)));
}
```

Output

```text
x velocity, top row (middle column) = [0.4793]  bottom row = [-0.0101]
x velocity down the middle column = [-0.0101, -0.0154, -0.0169, -0.0194, -0.0209, -0.0255, -0.0282, -0.0354, -0.0394, -0.0497, -0.0550, -0.0677, -0.0714, -0.0662, 0.0369, 0.4793]
```
<!-- /example -->

### Example 3

A velocity profile with the wrong number of cells for the face is rejected when the bounds are used.

<!-- example: natsci/reference/bounds/no_slip_3.cpp -->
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
  const auto bad = pair(pluss::series::ones({5}, pluss::ScalarType::Float64), pluss::series::zeros({5}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1), SeriesQuantity<common::Speed>::from_si(bad))});
  try {
    fluids::div_report(SeriesQuantity<common::Speed>::from_si(pluss::series::zeros({2, 8, 8}, pluss::ScalarType::Float64)), grid, bounds);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::vel_ghosts: velocity profile is not broadcastable to the face plane
```
<!-- /example -->

## See Also

- [`fluids::free_slip`](free_slip.md) lets the fluid slide along the wall.
- [`fluids::flow_bounds`](flow_bounds.md) combines the faces.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="free_slip.html">
    <span class="label">Next</span>
    <span class="title">free_slip</span>
  </a>
</div>
<!-- apiref:nav:end -->
