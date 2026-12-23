# `rans::initial_transport`

[Back to Reynolds-averaged turbulence models](../rans.md)

Uniform starting values of the closure variables.

## Signature

```cpp
rans::Transport rans::initial_transport(
    const rans::Closure& closure,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity,
    const fluids::IncompressibleState& state,
    double omega = 10.0);
```

## What It Does

Makes the variables that the closure carries from step to step, uniform over the grid of the state: {math}`\tilde\nu = `freestream{math}` \times \nu` for Spalart-Allmaras, and `omega` with {math}`k = `freestream{math}` \times \nu\,\omega` for SST (so that {math}`\nu_t \approx` freestream{math}` \times \nu`). Call it once, then hand the result to [`rans::advance`](advance.md) and keep the transport that each step returns.

`rans::Transport` with fields:

| Field | Type | Meaning |
|---|---|---|
| `nu_tilde` | `Series` | The modified viscosity, for Spalart-Allmaras (undefined for SST). |
| `k` | `Series` | The turbulent kinetic energy, for SST. |
| `omega` | `Series` | The specific dissipation, for SST. |

## Parameters

`closure`
: `rans::Closure` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `model` | `rans::Model` | `SpalartAllmaras` | `SpalartAllmaras` carries one variable, the modified viscosity {math}`\tilde\nu`; `KOmegaSST` carries the turbulent kinetic energy `k` and the specific dissipation `omega`. |
| `freestream` | `double` | `3` | The starting level away from walls, as a multiple of the molecular viscosity: {math}`\tilde\nu/\nu` for Spalart-Allmaras and {math}`\nu_t/\nu` for SST. |

`viscosity`
: The molecular kinematic viscosity.

`state`
: The `fluids::IncompressibleState` with its velocity and pressure. Only its grid shape is used.

`omega`
: The starting value of the specific dissipation for SST, in 1/s; Spalart-Allmaras ignores it.

## Returns

A `rans::Transport` with the variables of the closure defined.

## Errors

Does not raise errors of its own.

## Practical Examples

### Example 1

Spalart-Allmaras with the default freestream of 3: {math}`\tilde\nu = 3\nu` everywhere, and nothing is stored for SST.

<!-- example: natsci/reference/rans/initial_transport_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = rans::initial_transport(rans::Closure{}, viscosity, state);
  out.writeln("nu_tilde / nu =", flat(t.nu_tilde.div(nu).amin())[0], flat(t.nu_tilde.div(nu).amax())[0], " k defined =", t.k.defined(), " shape =", t.nu_tilde.sizes());
}
```

Output

```text
nu_tilde / nu = 3.0000 3.0000  k defined = false  shape = [10, 16]
```
<!-- /example -->

### Example 2

SST with a freestream of 5: `omega` is 10 and {math}`k = 5\nu\omega`.

<!-- example: natsci/reference/rans/initial_transport_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  rans::Closure closure;
  closure.model = rans::Model::KOmegaSST;
  closure.freestream = 5.0;
  const auto t = rans::initial_transport(closure, viscosity, state);
  out.writeln("omega =", flat(t.omega.amax())[0], " k =", flat(t.k.amax())[0], " 5 nu omega =", 5.0 * nu * 10.0, " nu_tilde defined =", t.nu_tilde.defined());
}
```

Output

```text
omega = 10.0000  k = 10.0000  5 nu omega = 10.0000  nu_tilde defined = false
```
<!-- /example -->

### Example 3

A different starting `omega` for SST scales `k` with it.

<!-- example: natsci/reference/rans/initial_transport_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  rans::Closure closure;
  closure.model = rans::Model::KOmegaSST;
  const auto a = rans::initial_transport(closure, viscosity, state);
  const auto b = rans::initial_transport(closure, viscosity, state, 40.0);
  out.writeln("k ratio =", flat(b.k.amax().div(a.k.amax()))[0], " omega ratio =", flat(b.omega.amax().div(a.omega.amax()))[0]);
}
```

Output

```text
k ratio = 4.0000  omega ratio = 4.0000
```
<!-- /example -->

## See Also

- [`rans::advance`](advance.md) updates the transport.
- [`rans::eddy_viscosity`](eddy_viscosity.md) turns it into a viscosity.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="solve_channel.html">
    <span class="label">Previous</span>
    <span class="title">solve_channel</span>
  </a>
  <a class="next-link" href="eddy_viscosity.html">
    <span class="label">Next</span>
    <span class="title">eddy_viscosity</span>
  </a>
</div>
<!-- apiref:nav:end -->
