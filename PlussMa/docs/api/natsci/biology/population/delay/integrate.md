# `delay::integrate`

[Back to Delay models](../delay.md)

Integrates a delay differential equation with a fixed-step method of steps.

## Signature

```cpp
delay::Path delay::integrate(
    const delay::DelayRate& f,
    const delay::History& history,
    double tau,
    double t_end,
    std::int64_t steps_per_delay);
```

## What It Does

Solves `x'(t) = f(x(t), x(t - tau))` for `t` from `0` to `t_end`, given the state for all `t <= 0`. The step is `tau / steps_per_delay`, so the delay is an exact whole number of steps and the delayed state is always available: either from the supplied history, or from the stored path, interpolated with a cubic Hermite curve at half steps. Each step is classical fourth-order Runge-Kutta. The state may have any shape `[..., S]`: extra leading axes are independent lanes integrated together.

Pick `steps_per_delay` by the accuracy you need; the global error falls with the fourth power of the step. The final time is rounded up to a whole step, so the last stored time can slightly exceed `t_end`.

## Parameters

`f`
: The right-hand side, called as `f(x, x_delayed)` and returning a `Series` of the same shape as `x`. `delay::hutchinson_rate` and `delay::nicholson_rate` are typical bodies.

`history`
: The state for `t <= 0`, called as `history(t)` and returning a `Series`; it fixes the shape of the state. A constant history ignores `t`.

`tau`
: The delay, positive.

`t_end`
: End time, non-negative.

`steps_per_delay`
: Steps per delay, at least 2. The step is `tau / steps_per_delay`.

## Returns

A `delay::Path`:

| Field | Type | Meaning |
|---|---|---|
| `times` | `std::vector<double>` | Node times `0, dt, 2 dt, ...`. |
| `states` | `std::vector<Series>` | The state at each node, shaped like the history. |

## Errors

`tau <= 0`, a negative `t_end`, or fewer than two steps per delay throws `pluss::Error`.

## Practical Examples

### Example 1

A linear equation with a known solution: `x' = -x(t - 1)` with history 1 gives `x(1) = 0` and `x(2) = -1/2`.

<!-- example: natsci/reference/delay/integrate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // x'(t) = -x(t - 1) with history x = 1 has the exact solution x(1) = 0 and x(2) = -1/2 (method of steps).
  const auto rate = [](const pluss::Series &, const pluss::Series &delayed) { return delayed.neg(); };
  const auto history = [](double) { return pluss::make_series({1.0}); };
  const auto path = delay::integrate(rate, history, 1.0, 2.0, 50);
  out.writeln("nodes =", path.times.size());
  out.writeln("x(2)  =", path.states[100].items<double>(), " exact -0.5");
  out.print_defaults(PrintOptions{}.sci(3));
  out.writeln("x(1)  =", path.states[50].items<double>(), " exact 0");
}
```

Output

```text
nodes = 101
x(2)  = [-0.50000000]  exact -0.5
x(1)  = [-6.176e-16]  exact 0
```
<!-- /example -->

### Example 2

A batch of two lanes of the delayed logistic below the threshold, both converging to `K`.

<!-- example: natsci/reference/delay/integrate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Hutchinson delayed logistic below the threshold settles at K = 10; two lanes start at 2 and 15 and are integrated together.
  const auto rate = [](const pluss::Series &x, const pluss::Series &xd) { return delay::hutchinson_rate(x, xd, 1.0, 10.0); };
  const auto history = [](double) { return pluss::make_series({2.0, 15.0}); };
  const auto path = delay::integrate(rate, history, 1.0, 40.0, 40);
  for (std::size_t t : {0, 5, 10, 20, 40})
    out.writeln("t =", path.times[t * 40], " N =", path.states[t * 40].items<double>());
}
```

Output

```text
t = 0.000000  N = [2.000000, 15.000000]
t = 5.000000  N = [8.981799, 10.683852]
t = 10.000000  N = [9.725684, 10.077223]
t = 20.000000  N = [9.987454, 9.997080]
t = 40.000000  N = [10.000007, 9.999988]
```
<!-- /example -->

### Example 3

The step size, and the errors for invalid settings.

<!-- example: natsci/reference/delay/integrate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // steps_per_delay sets the step tau / steps; invalid settings throw pluss::Error.
  const auto rate = [](const pluss::Series &x, const pluss::Series &xd) { return xd.sub(x); };
  const auto history = [](double) { return pluss::make_series({1.0}); };
  const auto path = delay::integrate(rate, history, 0.5, 1.0, 10);
  out.writeln("step =", path.times[1], " nodes =", path.times.size());
  try {
    delay::integrate(rate, history, -0.5, 1.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    delay::integrate(rate, history, 0.5, 1.0, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
step = 0.0500  nodes = 21
natsci: delay::integrate: need tau > 0, t_end >= 0 and at least two steps per delay
natsci: delay::integrate: need tau > 0, t_end >= 0 and at least two steps per delay
```
<!-- /example -->

## See Also

- [`delay::hutchinson_rate`](hutchinson_rate.md) and [`delay::nicholson_rate`](nicholson_rate.md) are ready-made right-hand sides.
- [`delay::hutchinson_critical_delay`](hutchinson_critical_delay.md) says where the logistic loses stability.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rightmost_root.html">
    <span class="label">Previous</span>
    <span class="title">rightmost_root</span>
  </a>
</div>
<!-- apiref:nav:end -->
