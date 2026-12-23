# `fluids::inlet`

[Back to Flow boundary conditions](../bounds.md)

A face where fluid enters with a given velocity.

## Signature

```cpp
fluids::FlowBound fluids::inlet(
    spatial::Face face,
    const common::SeriesQuantity<common::Speed>& velocity);
```

## What It Does

The condition of an opening where the velocity is given: the fluid enters (or leaves) with `velocity` at each cell of the face, and the pressure there is part of the solution. Pair it with an [`fluids::outlet`](outlet.md) on another face; the flux that enters must leave, or the projection of a closed box has no solution.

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

An inlet on the low x face with a uniform velocity of 1 m/s.

<!-- example: natsci/reference/bounds/inlet_1.cpp -->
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
  const auto profile = pair(pluss::series::ones({8}, pluss::ScalarType::Float64), pluss::series::zeros({8}, pluss::ScalarType::Float64));
  const auto rule = fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(profile));
  out.writeln("axis =", rule.face().axis, " inlet =", rule.kind() == fluids::FlowKind::Inlet);
}
```

Output

```text
axis = 0  inlet = true
```
<!-- /example -->

### Example 2

A uniform stream through the box is divergence-free: an inlet at the left and an outlet at the right, walls above and below.

<!-- example: natsci/reference/bounds/inlet_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const std::int64_t n = 8;
  const auto grid = spatial::make_box_grid({n, n}, {length(0.125), length(0.125)});
  const auto stream = pair(pluss::series::ones({n}, pluss::ScalarType::Float64), pluss::series::zeros({n}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(stream)), fluids::outlet(high(0)), fluids::free_slip(low(1)), fluids::free_slip(high(1))});
  const auto u = SeriesQuantity<common::Speed>::from_si(pair(pluss::series::ones({n, n}, pluss::ScalarType::Float64), zero_field(n, n)));
  out.writeln("divergence of a uniform stream =", flat(fluids::div_report(u, grid, bounds).max_abs.si_value()));
}
```

Output

```text
divergence of a uniform stream = [0.000e+00]
```
<!-- /example -->

### Example 3

A parabolic inlet: the profile {math}`4y(1-y)` of a channel, with its centre speed 1. The field that has this profile at every x has zero divergence in the report.

<!-- example: natsci/reference/bounds/inlet_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const std::int64_t nx = 8, ny = 16;
  const auto grid = spatial::make_box_grid({nx, ny}, {length(1.0 / nx), length(1.0 / ny)});
  const auto y = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(ny));
  const auto parabola = y.mul(pluss::series::ones_like(y).sub(y)).mul(4.0);
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(pair(parabola, pluss::series::zeros_like(parabola)))), fluids::outlet(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1))});
  const auto ux = parabola.reshape({1, ny}).expand({nx, ny}, true);
  const auto u = SeriesQuantity<common::Speed>::from_si(pair(ux, pluss::series::zeros_like(ux)));
  const auto r = fluids::div_report(u, grid, bounds);
  out.writeln("largest divergence =", flat(r.max_abs.si_value()), " mean =", flat(r.mean.si_value()));
}
```

Output

```text
largest divergence = [0.000e+00]  mean = [0.000e+00]
```
<!-- /example -->

### Example 4

An inlet profile with the wrong number of cells is rejected when the bounds are used.

<!-- example: natsci/reference/bounds/inlet_4.cpp -->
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
  const auto bad = pair(pluss::series::ones({3}, pluss::ScalarType::Float64), pluss::series::zeros({3}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(bad)), fluids::outlet(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1))});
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

- [`fluids::outlet`](outlet.md) is the opening where the pressure is given.
- [`fluids::flow_bounds`](flow_bounds.md) combines the faces.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="free_slip.html">
    <span class="label">Previous</span>
    <span class="title">free_slip</span>
  </a>
  <a class="next-link" href="outlet.html">
    <span class="label">Next</span>
    <span class="title">outlet</span>
  </a>
</div>
<!-- apiref:nav:end -->
