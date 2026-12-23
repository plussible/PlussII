# `fluids::free_slip`

[Back to Flow boundary conditions](../bounds.md)

A wall that lets the fluid slide.

## Signature

```cpp
fluids::FlowBound fluids::free_slip(spatial::Face face);

fluids::FlowBound fluids::free_slip(
    spatial::Face face,
    const common::SeriesQuantity<common::Speed>& velocity);
```

## What It Does

The condition of a symmetry plane or a frictionless wall: no fluid crosses it, but the fluid may move along it with no shear stress, so the velocity along the wall has no gradient across it. With `velocity` the flow along the wall is a given value instead. Use it to compute half of a symmetric flow.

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

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the velocity does not fit the face (reported when the bounds are used).

## Practical Examples

### Example 1

A free-slip rule at the top of the box.

<!-- example: natsci/reference/bounds/free_slip_1.cpp -->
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
  const auto rule = fluids::free_slip(high(1));
  out.writeln("axis =", rule.face().axis, " high side =", rule.face().side == spatial::Side::High, " free slip =", rule.kind() == fluids::FlowKind::FreeSlip);
}
```

Output

```text
axis = 1  high side = true  free slip = true
```
<!-- /example -->

### Example 2

Half a channel: the parabola {math}`u = y(2-y)` has its maximum at {math}`y = 1`, so a free-slip wall there and a no-slip wall at {math}`y = 0` describe it. The vorticity {math}`-\mathrm du/\mathrm dy = 2y - 2` is zero at the top row and close to -2 at the bottom.

<!-- example: natsci/reference/bounds/free_slip_2.cpp -->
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
  const std::int64_t nx = 4, ny = 32;
  const auto grid = spatial::make_box_grid({nx, ny}, {length(0.25), length(1.0 / ny)});
  const auto y = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(ny));
  const auto ux = y.mul(pluss::series::full_like(y, 2.0).sub(y)).reshape({1, ny}).expand({nx, ny}, true);
  const auto u = SeriesQuantity<common::Speed>::from_si(pair(ux, pluss::series::zeros_like(ux)));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::free_slip(high(1))});
  const auto w = fluids::vort(u, grid, bounds).si_value().select(0, 2);
  out.writeln("vorticity, first row =", flat(w.select(0, 0)), " last row =", flat(w.select(0, ny - 1)));
  out.writeln("exact 2y - 2 at the first and last cell centres =", 2.0 * (0.5 / ny) - 2.0, 2.0 * (1.0 - 0.5 / ny) - 2.0);
}
```

Output

```text
vorticity, first row = [-1.9609]  last row = [-0.0312]
exact 2y - 2 at the first and last cell centres = -1.9688 -0.0312
```
<!-- /example -->

### Example 3

A rule for an axis the grid does not have is rejected when the bounds are collected.

<!-- example: natsci/reference/bounds/free_slip_3.cpp -->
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
    fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::free_slip(spatial::Face{2, spatial::Side::High})});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::flow_bounds: face axis is out of range
```
<!-- /example -->

## See Also

- [`fluids::no_slip`](no_slip.md) is the sticking wall.
- [`fluids::flow_bounds`](flow_bounds.md) combines the faces.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="no_slip.html">
    <span class="label">Previous</span>
    <span class="title">no_slip</span>
  </a>
  <a class="next-link" href="inlet.html">
    <span class="label">Next</span>
    <span class="title">inlet</span>
  </a>
</div>
<!-- apiref:nav:end -->
