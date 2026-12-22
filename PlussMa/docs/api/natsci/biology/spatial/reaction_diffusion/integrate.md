# `sp::integrate`

[Back to Reaction-diffusion](../reaction_diffusion.md)

Step a reaction-diffusion system forward in time.

## Signature

```cpp
pluss::Series sp::integrate(
    const pluss::Series& u0,
    const pluss::Series& diffusion,
    const sp::Grid& g,
    const sp::Reaction& f,
    double t0,
    double t1,
    std::int64_t steps);
```

## What It Does

Integrates `du_s/dt = D_s lap(u_s) + f_s(u)` from `t0` to `t1` by `steps` equal steps of the classical fourth-order Runge-Kutta method and returns the final state. `sp::Reaction` is a function from the whole state to the reaction rates of the same shape, so the species can be coupled in any way; an empty reaction gives pure diffusion. The method is explicit, so the step must be small enough for the diffusion: the call is refused when `(t1 - t0) / steps` exceeds 1.39 times `h^2 / (2 d D_max)`, with `h` the smallest cell width and `d` the number of spatial dimensions in the usual case of equal widths. Use more steps for finer grids.

## Parameters

`u0`
: The initial state `[..., S, n_1, ...]`: lanes (parameter sweeps, initial conditions), then species, then space.

`diffusion`
: The diffusion coefficient of each species `[S]`, or a single value `[1]` shared by all.

`g`
: The grid.

`f`
: The reaction rates as a function of the state, or an empty function for pure diffusion.

`t0`, `t1`
: Start and end times.

`steps`
: The number of steps; more steps give a smaller error and a stable step.

## Returns

A `Series` shaped like `u0` at time `t1`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the step is too large for the diffusion, when the state has no species axis, or when `diffusion` does not have one value per species.

## Practical Examples

### Example 1

Pure diffusion of a cosine mode with no-flux ends: the amplitude decays by `exp(D lambda t)` with the discrete eigenvalue `lambda`, and the profile keeps its shape.

<!-- example: natsci/reference/reaction_diffusion/integrate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 40;
  const double length = 2.0, pi = std::acos(-1.0), d = 0.5, t = 1.0;
  const auto g = sp::box({n}, {length});
  const double h = g.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto u0 = x.mul(pi / length).cos().unsqueeze(0);
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * pi * h / length), 2);
  const auto u = sp::integrate(u0, pluss::make_series({d}), g, sp::Reaction{}, 0.0, t, 500);
  out.writeln("largest error against exp(D lambda t) u0 =", u.sub(u0.mul(std::exp(d * eigenvalue * t))).abs().amax().item<double>());
}
```

Output

```text
largest error against exp(D lambda t) u0 = 1.11e-13
```
<!-- /example -->

### Example 2

Conservation: with no-flux ends diffusion keeps the total amount constant while a narrow bump spreads out and its peak falls.

<!-- example: natsci/reference/reaction_diffusion/integrate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const std::int64_t n = 80;
  const auto g = sp::box({n}, {2.0});
  const double h = g.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto u0 = x.sub(1.0).div(0.1).square().neg().exp().unsqueeze(0);
  const auto u = sp::integrate(u0, pluss::make_series({0.1}), g, sp::Reaction{}, 0.0, 1.0, 1000);
  out.writeln("total before =", u0.sum().item<double>() * h, " after =", u.sum().item<double>() * h);
  out.writeln("peak before =", u0.amax().item<double>(), " after =", u.amax().item<double>());
}
```

Output

```text
total before = 0.177245  after = 0.177245
peak before = 0.984496  after = 0.156191
```
<!-- /example -->

### Example 3

A reaction: logistic growth `1.5 u (1 - u)` of a uniform field from 0.1 has no spatial structure to diffuse, so the field follows `1 / (1 + 9 e^{-1.5 t})`.

<!-- example: natsci/reference/reaction_diffusion/integrate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto g = sp::box({40}, {2.0});
  const sp::Reaction growth = [](const pluss::Series &u) { return u.mul(u.neg().add(1.0)).mul(1.5); };
  const auto u0 = pluss::make_series({0.1}).expand({1, 40}).contiguous();
  const auto u = sp::integrate(u0, pluss::make_series({0.3}), g, growth, 0.0, 2.0, 500);
  out.writeln("field =", u.select(1, 0).items<double>()[0], " closed =", 1.0 / (1.0 + 9.0 * std::exp(-3.0)));
}
```

Output

```text
field = 0.690568  closed = 0.690568
```
<!-- /example -->

### Example 4

Species with their own diffusion coefficients: two copies of the same cosine mode diffuse with `D = 0.2` and `D = 1.0`, and decay at their own rates.

<!-- example: natsci/reference/reaction_diffusion/integrate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const std::int64_t n = 40;
  const double length = 2.0, pi = std::acos(-1.0), t = 0.5;
  const auto g = sp::box({n}, {length});
  const double h = g.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto mode = x.mul(pi / length).cos();
  const auto u0 = pluss::series::pile({mode, mode}, 0);
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * pi * h / length), 2);
  const auto u = sp::integrate(u0, pluss::make_series({0.2, 1.0}), g, sp::Reaction{}, 0.0, t, 400);
  out.writeln("decay factors =", u.div(u0).select(1, 5).items<double>());
  out.writeln("closed        =", std::vector<double>{std::exp(0.2 * eigenvalue * t), std::exp(1.0 * eigenvalue * t)});
}
```

Output

```text
decay factors = [0.781443, 0.291398]
closed        = [0.781443, 0.291398]
```
<!-- /example -->

### Example 5

A step that is too large for the diffusion is refused: 10 steps over 1 time unit on a fine grid.

<!-- example: natsci/reference/reaction_diffusion/integrate_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto g = sp::box({100}, {1.0});
  const auto u0 = pluss::series::ones({1, 100}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  try {
    sp::integrate(u0, pluss::make_series({1.0}), g, sp::Reaction{}, 0.0, 1.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: spatial::integrate: the step is too large for the diffusion (RK4 is unstable above about 1.39 times max_stable_dt); use more steps
```
<!-- /example -->

## See Also

- [`sp::laplacian`](laplacian.md) is the diffusion operator.
- [`sp::box`](box.md) builds the grid.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="laplacian.html">
    <span class="label">Previous</span>
    <span class="title">laplacian</span>
  </a>
</div>
<!-- apiref:nav:end -->
