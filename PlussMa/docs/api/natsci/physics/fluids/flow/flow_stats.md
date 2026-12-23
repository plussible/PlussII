# `fluids::flow_stats`

[Back to Incompressible flow](../flow.md)

Energy, enstrophy and dissipation of a flow.

## Signature

```cpp
fluids::FlowStats fluids::flow_stats(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::PeriodicGrid& grid,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity);

fluids::FlowStats fluids::flow_stats(
    const common::SeriesQuantity<common::Speed>& velocity,
    const spatial::BoxGrid& grid,
    const fluids::FlowBounds& bounds,
    const common::ScalarQuantity<fluids::Density>& density,
    const common::ScalarQuantity<fluids::KinematicViscosity>& viscosity);
```

## What It Does

The usual diagnostics of a flow in one call: the vorticity and strain fields, the kinetic energy density {math}`\tfrac12\rho|\mathbf u|^2` and the viscous dissipation {math}`2\nu S_{ij}S_{ij}` in every cell, their means over the grid, the mean enstrophy {math}`\tfrac12\langle\omega^2\rangle`, the largest speed, and the divergence report. For a flow in a periodic box the mean dissipation is minus the rate of change of the mean kinetic energy.

`fluids::FlowStats` with fields:

| Field | Type | Meaning |
|---|---|---|
| `vorticity` | `SeriesQuantity<Frequency>` | The vorticity of [`fluids::vort`](vort.md). |
| `strain_rate` | `SeriesQuantity<Frequency>` | The strain tensor of [`fluids::strain`](strain.md). |
| `kinetic_density` | `SeriesQuantity<Pressure>` | {math}`\tfrac12\rho|\mathbf u|^2` in every cell. |
| `dissipation` | `SeriesQuantity<fluids::SpecificPower>` | {math}`2\nu S_{ij}S_{ij}` in every cell. |
| `kinetic_mean` | `SeriesQuantity<Pressure>` | The mean kinetic energy density. |
| `enstrophy_mean` | `SeriesQuantity<fluids::VortSquared>` | The mean of {math}`\tfrac12\omega^2`. |
| `dissipation_mean` | `SeriesQuantity<fluids::SpecificPower>` | The mean dissipation. |
| `speed_max` | `SeriesQuantity<Speed>` | The largest speed. |
| `divergence` | `fluids::DivergenceReport` | The report of [`fluids::div_report`](div_report.md). |

## Parameters

`velocity`
: The velocity field.

`grid`
: A `spatial::PeriodicGrid` (every axis wraps around) or a `spatial::BoxGrid` (walls and openings, which also needs `bounds`).

`bounds`
: The `fluids::FlowBounds` of a box grid, from [`fluids::flow_bounds`](../bounds/flow_bounds.md); not used with a periodic grid.

`density`
: The fluid density, positive.

`viscosity`
: The kinematic viscosity, not negative.

## Returns

A `fluids::FlowStats`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::`) when the density is not positive, the viscosity is negative, or the velocity does not match the grid.

## Practical Examples

### Example 1

The Taylor-Green vortex with {math}`\nu = 0.1`: the mean kinetic energy is 0.25, and the mean enstrophy and the mean dissipation are close to their exact values 0.5 and {math}`\nu = 0.1` (to about 1%, the error of a 32 by 32 grid).

<!-- example: natsci/reference/flow/flow_stats_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto grid = periodic(32);
  const auto st = fluids::flow_stats(speed(vortex(grid, 0.1, 0.0)), grid, density, viscosity);
  out.writeln("kinetic mean =", flat(st.kinetic_mean.si_value()), " enstrophy mean =", flat(st.enstrophy_mean.si_value()), " dissipation mean =", flat(st.dissipation_mean.si_value()), " largest speed =", flat(st.speed_max.si_value()));
}
```

Output

```text
kinetic mean = [0.25000]  enstrophy mean = [0.49361]  dissipation mean = [0.09872]  largest speed = [0.99044]
```
<!-- /example -->

### Example 2

The energy balance: the mean dissipation equals {math}`-\mathrm{d}E/\mathrm{d}t`, where {math}`E = 0.25 e^{-4\nu t}`, so at {math}`t = 0` it is {math}`4\nu E = 0.1`. The decay found from two states a short time apart agrees to about 1%, the error of the grid.

<!-- example: natsci/reference/flow/flow_stats_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto grid = periodic(32);
  const auto a = fluids::flow_stats(speed(vortex(grid, 0.1, 0.0)), grid, density, viscosity);
  const auto b = fluids::flow_stats(speed(vortex(grid, 0.1, 0.01)), grid, density, viscosity);
  const double rate = (flat(a.kinetic_mean.si_value())[0] - flat(b.kinetic_mean.si_value())[0]) / 0.01;
  out.writeln("dissipation mean =", flat(a.dissipation_mean.si_value()), " -dE/dt from two states =", rate);
}
```

Output

```text
dissipation mean = [0.09872]  -dE/dt from two states = 0.09980
```
<!-- /example -->

### Example 3

A box grid: the channel in the box grid.

<!-- example: natsci/reference/flow/flow_stats_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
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
  const auto st = fluids::flow_stats(state.velocity(), grid, bounds, density, viscosity);
  out.writeln("kinetic mean =", flat(st.kinetic_mean.si_value()), " largest speed =", flat(st.speed_max.si_value()), " dissipation mean =", flat(st.dissipation_mean.si_value()));
}
```

Output

```text
kinetic mean = [0.06732]  largest speed = [0.50000]  dissipation mean = [0.26562]
```
<!-- /example -->

### Example 4

A density that is not positive is rejected.

<!-- example: natsci/reference/flow/flow_stats_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  const auto grid = periodic(8);
  try {
    fluids::flow_stats(speed(vortex(grid, 0.1, 0.0)), grid, ScalarQuantity<fluids::Density>::from_si(0.0), viscosity);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::flow_stats: density must be finite and positive
```
<!-- /example -->

## See Also

- [`fluids::strain`](strain.md), [`fluids::vort`](vort.md), [`fluids::div_report`](div_report.md) are the parts.
- [`fluids::evolve`](evolve.md) produces the states to measure.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stress.html">
    <span class="label">Previous</span>
    <span class="title">stress</span>
  </a>
  <a class="next-link" href="mom_rate.html">
    <span class="label">Next</span>
    <span class="title">mom_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
