# `ctl::steady_state`

[Back to Metabolic control analysis](../control.md)

The steady-state concentrations of a network with any rate law.

## Signature

```cpp
ctl::SteadyState ctl::steady_state(
    const ctl::RateFn& v,
    const pluss::Series& stoichiometry,
    const pluss::Series& x0,
    const pluss::Series& conservation,
    const pluss::Series& totals,
    double tolerance = 1e-12,
    std::int64_t max_iterations = 100);
```

## What It Does

Solves `N v(x) = 0` for the concentrations by a damped Newton iteration on every lane at once, keeping the concentrations positive. With conservation laws it solves the combined system `N v(x) = 0`, `Gamma x = totals`, which fixes the conserved totals. The steady state is the point at which control coefficients are evaluated.

`ctl::SteadyState` with fields:

| Field | Type | Meaning |
|---|---|---|
| `state` | `Series` `[..., S]` | The concentrations. |
| `residual` | `Series` `[...]` | The largest `|N v|` of each lane. |
| `iterations` | `std::int64_t` | The number of Newton steps taken. |
| `converged` | `bool` | Whether every lane reached the tolerance. |

## Parameters

`v`
: The rate law.

`stoichiometry`
: The matrix `N` `[S, R]`.

`x0`
: The starting concentrations `[..., S]`, all positive; lanes in the leading axes.

`conservation`
: The matrix `Gamma` `[C, S]`, or an undefined `Series` when there is none.

`totals`
: The conserved totals `[..., C]`, or an undefined `Series` when there is no conservation.

`tolerance`
: The residual below which a lane has converged.

`max_iterations`
: The most Newton steps.

## Returns

`ctl::SteadyState`, see the fields above.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when a starting concentration is not positive.

## Practical Examples

### Example 1

The open pathway has a closed-form steady state, `S1 = 1.17647`, `S2 = 0.94118`; the iteration finds it from an arbitrary start.

<!-- example: natsci/reference/control/steady_state_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto s = ctl::steady_state(rates, stoich, pluss::make_series({1.0, 1.0}), none, none);
  out.writeln("state =", s.state.items<double>(), " closed =", std::vector<double>{20.0 / 17.0, 16.0 / 17.0});
  out.writeln("converged =", s.converged, " iterations =", s.iterations);
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("residual =", s.residual.item<double>());
}
```

Output

```text
state = [1.176471, 0.941176]  closed = [1.176471, 0.941176]
converged = true  iterations = 2
residual = 2.2e-16
```
<!-- /example -->

### Example 2

A closed system with a conserved total: `A <-> B <-> C` with rate constants 2 and 1, 1 and 0.5, total 3. At equilibrium `B = 2A` and `C = 2B`, so `A = 3/7`.

<!-- example: natsci/reference/control/steady_state_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const ctl::RateFn rates = [](const pluss::Series &x) {
    const auto a = x.select(-1, 0), b = x.select(-1, 1), c = x.select(-1, 2);
    return pluss::series::pile({a.mul(2.0).sub(b), b.sub(c.mul(0.5))}, -1);
  };
  const auto gamma = ctl::conservation_laws(stoich);
  const auto total = gamma.matmul(pluss::make_series({1.0, 1.0, 1.0}).unsqueeze(-1)).reshape({1});
  const auto s = ctl::steady_state(rates, stoich, pluss::make_series({1.0, 1.0, 1.0}), gamma, total);
  out.writeln("state =", s.state.items<double>(), " closed =", std::vector<double>{3.0 / 7.0, 6.0 / 7.0, 12.0 / 7.0});
  out.writeln("converged =", s.converged);
}
```

Output

```text
state = [0.428571, 0.857143, 1.714286]  closed = [0.428571, 0.857143, 1.714286]
converged = true
```
<!-- /example -->

### Example 3

Lanes: three starting points, one lane each, from far below to far above the steady state. Every lane reaches the same concentrations; the iteration count is that of the slowest lane.

<!-- example: natsci/reference/control/steady_state_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const ctl::RateFn rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto starts = pluss::make_series({0.1, 0.1,   1.0, 1.0,   10.0, 5.0}).reshape({3, 2});
  const auto s = ctl::steady_state(rates, stoich, starts, pluss::series::undefined(), pluss::series::undefined());
  out.writeln("start S1 =", starts.select(1, 0).items<double>());
  out.writeln("final S1 =", s.state.select(1, 0).items<double>(), " closed =", 20.0 / 17.0);
  out.writeln("final S2 =", s.state.select(1, 1).items<double>(), " closed =", 16.0 / 17.0);
  out.writeln("converged =", s.converged, " iterations =", s.iterations);
}
```

Output

```text
start S1 = [0.10000, 1.00000, 10.00000]
final S1 = [1.17647, 1.17647, 1.17647]  closed = 1.17647
final S2 = [0.94118, 0.94118, 0.94118]  closed = 0.94118
converged = true  iterations = 3
```
<!-- /example -->

### Example 4

A starting concentration of zero is rejected.

<!-- example: natsci/reference/control/steady_state_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  try {
    ctl::steady_state(rates, stoich, pluss::make_series({0.0, 1.0}), none, none);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: control::steady_state: initial guess must be strictly positive
```
<!-- /example -->

## See Also

- [`ctl::elasticities`](elasticities.md) and [`ctl::coefficients`](coefficients.md) are evaluated at its result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="coefficients.html">
    <span class="label">Previous</span>
    <span class="title">coefficients</span>
  </a>
  <a class="next-link" href="response.html">
    <span class="label">Next</span>
    <span class="title">response</span>
  </a>
</div>
<!-- apiref:nav:end -->
