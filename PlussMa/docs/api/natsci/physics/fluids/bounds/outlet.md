# `fluids::outlet`

[Back to Flow boundary conditions](../bounds.md)

A face where fluid leaves freely.

## Signature

```cpp
fluids::FlowBound fluids::outlet(spatial::Face face);

template <common::QuantityRep Rep>
fluids::FlowBound fluids::outlet(
    spatial::Face face,
    const common::Quantity<common::Pressure, Rep>& pressure);
```

## What It Does

The condition of an opening where the fluid leaves: the velocity there is free to follow the flow inside and the pressure is fixed (zero unless you give `pressure`). Pair it with an [`fluids::inlet`](inlet.md). A fixed pressure sets the pressure level of the whole flow, which an incompressible flow otherwise does not have.

`fluids::FlowBound` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `face()` | `spatial::Face` | The face the rule covers. |
| `kind()` | `fluids::FlowKind` | `NoSlip`, `FreeSlip`, `Inlet` or `Outlet`. |
| `zeroed()` | `fluids::FlowBound` | The same rule with its velocity and pressure values set to zero. |

## Parameters

`face`
: The face of the box that the rule covers: `spatial::Face{axis, side}` with the axis number and `spatial::Side::Low` or `spatial::Side::High`.

`pressure`
: The pressure held at the face, a scalar or a series of cells of the face, in Pa. Leave it out for zero.

`Rep`
: The numeric representation of the pressure, deduced from the argument: a host scalar or a `pluss::Series`.

## Returns

A `fluids::FlowBound`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the pressure does not fit the face (reported when the bounds are used).

## Practical Examples

### Example 1

An outlet at the high x face.

<!-- example: natsci/reference/bounds/outlet_1.cpp -->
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
  const auto rule = fluids::outlet(high(0));
  out.writeln("axis =", rule.face().axis, " high side =", rule.face().side == spatial::Side::High, " outlet =", rule.kind() == fluids::FlowKind::Outlet);
}
```

Output

```text
axis = 0  high side = true  outlet = true
```
<!-- /example -->

### Example 2

A pressure for the outlet: a uniform stream with a pressure field of 2 Pa and the pressure 2 Pa held at the outlet needs no correction, so the pressure correction and the change of the velocity are zero.

<!-- example: natsci/reference/bounds/outlet_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const std::int64_t nx = 8, ny = 8;
  const auto grid = spatial::make_box_grid({nx, ny}, {length(0.125), length(0.125)});
  const auto stream = pair(pluss::series::ones({ny}, pluss::ScalarType::Float64), pluss::series::zeros({ny}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(stream)), fluids::outlet(high(0), ScalarQuantity<common::Pressure>::from_si(2.0)), fluids::free_slip(low(1)), fluids::free_slip(high(1))});
  const auto st = fluids::make_state(SeriesQuantity<common::Speed>::from_si(pair(pluss::series::ones({nx, ny}, pluss::ScalarType::Float64), zero_field(nx, ny))), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({nx, ny}, 2.0, pluss::ScalarType::Float64)), grid);
  const auto r = fluids::project(st, grid, bounds, density, seconds(0.1));
  out.writeln("largest pressure correction =", flat(r.pressure_correction.si_value().abs().amax())[0], " largest velocity change =", flat(r.state.velocity().si_value().sub(st.velocity().si_value()).abs().amax())[0]);
}
```

Output

```text
largest pressure correction = 0.0000e+00  largest velocity change = 0.0000e+00
```
<!-- /example -->

### Example 3

A face outside the grid is rejected when the bounds are collected.

<!-- example: natsci/reference/bounds/outlet_3.cpp -->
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
    fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::outlet(spatial::Face{3, spatial::Side::High}), fluids::no_slip(low(1)), fluids::no_slip(high(1))});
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

- [`fluids::inlet`](inlet.md) is the opening where the velocity is given.
- [`fluids::flow_bounds`](flow_bounds.md) combines the faces.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="inlet.html">
    <span class="label">Previous</span>
    <span class="title">inlet</span>
  </a>
  <a class="next-link" href="flow_bounds.html">
    <span class="label">Next</span>
    <span class="title">flow_bounds</span>
  </a>
</div>
<!-- apiref:nav:end -->
