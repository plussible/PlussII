# `rans::eddy_viscosity`

[Back to Reynolds-averaged turbulence models](../rans.md)

The eddy viscosity of a Reynolds-averaged model.

## Signature

```cpp
common::SeriesQuantity<fluids::KinematicViscosity> rans::eddy_viscosity(
    const fluids::IncompressibleState& state,
    const rans::Transport& transport,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const rans::Closure& closure = {});
```

## What It Does

Turns the transported variables of the model and the resolved strain into the eddy viscosity {math}`\nu_t` in every cell: {math}`\nu_t = \tilde\nu f_{v1}(\tilde\nu/\nu)` for Spalart-Allmaras and {math}`\nu_t = a_1 k/\max(a_1\omega, S F_2)` for SST. The distance to the walls of the box enters the SST blending.

## Parameters

`state`
: The `fluids::IncompressibleState` with its velocity and pressure.

`transport`
: The `rans::Transport` carrying the variables of the closure, from [`rans::initial_transport`](initial_transport.md) or a previous step. It has the fields `nu_tilde` (Spalart-Allmaras) and `k` and `omega` (SST), each a `pluss::Series` of the shape of the pressure.

`grid`, `bounds`
: The `spatial::BoxGrid` and its `fluids::FlowBounds`.

`viscosity`
: The molecular kinematic viscosity.

`closure`
: `rans::Closure` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `model` | `rans::Model` | `SpalartAllmaras` | `SpalartAllmaras` carries one variable, the modified viscosity {math}`\tilde\nu`; `KOmegaSST` carries the turbulent kinetic energy `k` and the specific dissipation `omega`. |
| `freestream` | `double` | `3` | The starting level away from walls, as a multiple of the molecular viscosity: {math}`\tilde\nu/\nu` for Spalart-Allmaras and {math}`\nu_t/\nu` for SST. |

## Returns

A `SeriesQuantity<fluids::KinematicViscosity>` with the shape of the pressure field.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::rans::`) when the transport lacks the variables of the closure (a Spalart-Allmaras transport for SST, or the reverse).

## Practical Examples

### Example 1

Spalart-Allmaras at its start: with {math}`\chi = 3`, {math}`f_{v1} = 27/(27 + 7.1^3) = 0.0701`, so {math}`\nu_t = 3\nu f_{v1}`.

<!-- example: natsci/reference/rans/eddy_viscosity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  // a channel 1 long and 1 high with walls at the bottom and the top, driven by a steady body acceleration g; the discrete equilibrium is a parabola in y
  const std::int64_t nx = 10, ny = 16;
  const double nu = 0.2, g = 0.8, hy = 1.0 / ny, mid = 0.5 * (ny - 1), curve = hy * hy / (2.0 * nu);
  const double peak = 0.5 * curve * ((mid + 1.0) * (mid + 1.0) + mid * mid);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(nu);
  const auto grid = spatial::make_box_grid({nx, ny}, {ScalarQuantity<common::Length>::from_si(1.0 / nx), ScalarQuantity<common::Length>::from_si(hy)});
  const auto j = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64);
  const auto profile = j.sub(mid).square().mul(-curve).add(peak).mul(g);
  const auto ux = profile.reshape({1, ny}).expand({nx, ny}, true);
  const auto velocity = pair(ux, pluss::series::zeros_like(ux));
  const auto state = fluids::make_state(SeriesQuantity<common::Speed>::from_si(velocity), SeriesQuantity<common::Pressure>::from_si(pluss::series::zeros_like(ux)), grid);
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet({0, spatial::Side::Low}, SeriesQuantity<common::Speed>::from_si(pair(profile, pluss::series::zeros_like(profile)))),
                                                 fluids::outlet({0, spatial::Side::High}),
                                                 fluids::no_slip({1, spatial::Side::Low}),
                                                 fluids::no_slip({1, spatial::Side::High})});
  const auto push = pair(pluss::series::full_like(ux, g), pluss::series::zeros_like(ux));
  const fluids::BodyFn body = [push](ScalarQuantity<common::Time>, const fluids::IncompressibleState &) { return SeriesQuantity<common::Acceleration>::from_si(push); };
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto t = rans::initial_transport(rans::Closure{}, viscosity, state);
  const auto nut = rans::eddy_viscosity(state, t, grid, bounds, viscosity).si_value();
  const double fv1 = 27.0 / (27.0 + std::pow(7.1, 3));
  out.writeln("eddy viscosity =", flat(nut.amax())[0], " 3 nu fv1 =", 3.0 * nu * fv1);
}
```

Output

```text
eddy viscosity = 0.042088  3 nu fv1 = 0.042088
```
<!-- /example -->

### Example 2

SST: the eddy viscosity cannot exceed {math}`k/\omega = 3\nu`, and at the start, where the strain is weak against {math}`a_1\omega`, it is equal to it in every cell.

<!-- example: natsci/reference/rans/eddy_viscosity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  // a channel 1 long and 1 high with walls at the bottom and the top, driven by a steady body acceleration g; the discrete equilibrium is a parabola in y
  const std::int64_t nx = 10, ny = 16;
  const double nu = 0.2, g = 0.8, hy = 1.0 / ny, mid = 0.5 * (ny - 1), curve = hy * hy / (2.0 * nu);
  const double peak = 0.5 * curve * ((mid + 1.0) * (mid + 1.0) + mid * mid);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(nu);
  const auto grid = spatial::make_box_grid({nx, ny}, {ScalarQuantity<common::Length>::from_si(1.0 / nx), ScalarQuantity<common::Length>::from_si(hy)});
  const auto j = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64);
  const auto profile = j.sub(mid).square().mul(-curve).add(peak).mul(g);
  const auto ux = profile.reshape({1, ny}).expand({nx, ny}, true);
  const auto velocity = pair(ux, pluss::series::zeros_like(ux));
  const auto state = fluids::make_state(SeriesQuantity<common::Speed>::from_si(velocity), SeriesQuantity<common::Pressure>::from_si(pluss::series::zeros_like(ux)), grid);
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet({0, spatial::Side::Low}, SeriesQuantity<common::Speed>::from_si(pair(profile, pluss::series::zeros_like(profile)))),
                                                 fluids::outlet({0, spatial::Side::High}),
                                                 fluids::no_slip({1, spatial::Side::Low}),
                                                 fluids::no_slip({1, spatial::Side::High})});
  const auto push = pair(pluss::series::full_like(ux, g), pluss::series::zeros_like(ux));
  const fluids::BodyFn body = [push](ScalarQuantity<common::Time>, const fluids::IncompressibleState &) { return SeriesQuantity<common::Acceleration>::from_si(push); };
  out.print_defaults(PrintOptions{}.fixed(5));
  rans::Closure closure;
  closure.model = rans::Model::KOmegaSST;
  const auto t = rans::initial_transport(closure, viscosity, state);
  const auto nut = rans::eddy_viscosity(state, t, grid, bounds, viscosity, closure).si_value();
  out.writeln("largest =", flat(nut.amax())[0], " smallest =", flat(nut.amin())[0], " k/omega =", 3.0 * nu);
}
```

Output

```text
largest = 0.60000  smallest = 0.60000  k/omega = 0.60000
```
<!-- /example -->

### Example 3

A transport from one model cannot serve the other.

<!-- example: natsci/reference/rans/eddy_viscosity_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  // a channel 1 long and 1 high with walls at the bottom and the top, driven by a steady body acceleration g; the discrete equilibrium is a parabola in y
  const std::int64_t nx = 10, ny = 16;
  const double nu = 0.2, g = 0.8, hy = 1.0 / ny, mid = 0.5 * (ny - 1), curve = hy * hy / (2.0 * nu);
  const double peak = 0.5 * curve * ((mid + 1.0) * (mid + 1.0) + mid * mid);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(nu);
  const auto grid = spatial::make_box_grid({nx, ny}, {ScalarQuantity<common::Length>::from_si(1.0 / nx), ScalarQuantity<common::Length>::from_si(hy)});
  const auto j = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64);
  const auto profile = j.sub(mid).square().mul(-curve).add(peak).mul(g);
  const auto ux = profile.reshape({1, ny}).expand({nx, ny}, true);
  const auto velocity = pair(ux, pluss::series::zeros_like(ux));
  const auto state = fluids::make_state(SeriesQuantity<common::Speed>::from_si(velocity), SeriesQuantity<common::Pressure>::from_si(pluss::series::zeros_like(ux)), grid);
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet({0, spatial::Side::Low}, SeriesQuantity<common::Speed>::from_si(pair(profile, pluss::series::zeros_like(profile)))),
                                                 fluids::outlet({0, spatial::Side::High}),
                                                 fluids::no_slip({1, spatial::Side::Low}),
                                                 fluids::no_slip({1, spatial::Side::High})});
  const auto push = pair(pluss::series::full_like(ux, g), pluss::series::zeros_like(ux));
  const fluids::BodyFn body = [push](ScalarQuantity<common::Time>, const fluids::IncompressibleState &) { return SeriesQuantity<common::Acceleration>::from_si(push); };
  rans::Closure sst;
  sst.model = rans::Model::KOmegaSST;
  const auto t = rans::initial_transport(rans::Closure{}, viscosity, state);
  try {
    rans::eddy_viscosity(state, t, grid, bounds, viscosity, sst);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::rans::eddy_viscosity: the k-omega SST closure needs a transport that carries k and omega (make it with rans::initial_transport using the same closure)
```
<!-- /example -->

## See Also

- [`rans::initial_transport`](initial_transport.md) makes a transport.
- [`rans::advance`](advance.md) uses it in a step.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="initial_transport.html">
    <span class="label">Previous</span>
    <span class="title">initial_transport</span>
  </a>
  <a class="next-link" href="advance.html">
    <span class="label">Next</span>
    <span class="title">advance</span>
  </a>
</div>
<!-- apiref:nav:end -->
