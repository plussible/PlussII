# `com::chemostat_rate`

[Back to Community ecology](../community.md)

The right-hand side of a chemostat with one limiting resource and several consumers.

## Signature

```cpp
pluss::Series com::chemostat_rate(
    const pluss::Series& state,
    double dilution,
    double supply,
    const pluss::Series& mu_max,
    const pluss::Series& half,
    const pluss::Series& mortality,
    const pluss::Series& yield);
```

## What It Does

The state is the resource `R` followed by the consumer densities `N_i`. With Monod uptake `mu_i(R) = mu_max,i R / (K_i + R)`,

```{math}
\frac{dR}{dt} = D (S_0 - R) - \sum_i \frac{\mu_i(R) N_i}{y_i}, \qquad \frac{dN_i}{dt} = N_i \left(\mu_i(R) - m_i\right).
```

The function returns the rates, for use in any integrator. At equilibrium a surviving species has `mu_i(R) = m_i`, so the resource sits at `R*_i`; the species with the smallest [`com::r_star`](r_star.md) excludes the rest.

## Parameters

`state`
: `[..., 1 + n]`: resource first, then the `n` consumer densities.

`dilution`
: Dilution rate `D`. Higher dilution flushes the resource faster.

`supply`
: Inflow resource concentration `S_0`.

`mu_max`
: Maximum uptake rates `[n]` (or lane-broadcastable).

`half`
: Half-saturation constants `K_i`, `[n]`.

`mortality`
: Loss rates `m_i`, `[n]`.

`yield`
: Biomass per unit resource `y_i`, `[n]`.

## Returns

A `Series` shaped like `state` holding `(dR/dt, dN_1/dt, ...)`.

## Errors

None are raised.

## Practical Examples

### Example 1

At the single-species equilibrium `R* = m K / (mu_max - m)`, `N* = y D (S0 - R*) / m`, all rates vanish.

<!-- example: natsci/reference/community/chemostat_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double dilution = 0.2, supply = 10.0;
  const auto mu_max = pluss::make_series({1.0}), half = pluss::make_series({2.0}), mortality = pluss::make_series({0.2}), yield = pluss::make_series({0.5});
  const auto rstar = com::r_star(mu_max, half, mortality);
  const auto n = rstar.neg().add(supply).mul(dilution * 0.5 / 0.2);
  const auto state = pluss::series::unite({rstar, n}, -1);
  out.writeln("R* =", rstar.items<double>(), " N* =", n.items<double>());
  out.writeln("rates at equilibrium =", com::chemostat_rate(state, dilution, supply, mu_max, half, mortality, yield).items<double>());
}
```

Output

```text
R* = [5.00e-01]  N* = [4.75e+00]
rates at equilibrium = [0.00e+00, 0.00e+00]
```
<!-- /example -->

### Example 2

Away from equilibrium: a vessel with no resource and a small inoculum (the consumer declines), one with resource 5 and the inoculum (the consumer grows and the resource is drawn down), and one with resource 5 and no consumer (nothing grows).

<!-- example: natsci/reference/community/chemostat_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mu_max = pluss::make_series({1.0}), half = pluss::make_series({2.0}), mortality = pluss::make_series({0.2}), yield = pluss::make_series({0.5});
  const auto state = pluss::make_series({0.0, 0.1, 5.0, 0.1, 5.0, 0.0}).reshape({3, 2});
  out.writeln("rates (R = 0, N = 0.1)  =", com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).select(0, 0).items<double>());
  out.writeln("rates (R = 5, N = 0.1)  =", com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).select(0, 1).items<double>());
  out.writeln("rates (R = 5, N = 0.0)  =", com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).select(0, 2).items<double>());
}
```

Output

```text
rates (R = 0, N = 0.1)  = [2.0000, -0.0200]
rates (R = 5, N = 0.1)  = [0.8571, 0.0514]
rates (R = 5, N = 0.0)  = [1.0000, 0.0000]
```
<!-- /example -->

### Example 3

Competition for one resource: stepping the rates forward with Euler's method, the species with the smaller `R*` excludes the other.

<!-- example: natsci/reference/community/chemostat_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mu_max = pluss::make_series({1.0, 0.8}), half = pluss::make_series({2.0, 1.0}), mortality = pluss::make_series({0.2, 0.2}), yield = pluss::make_series({0.5, 0.5});
  out.writeln("R* =", com::r_star(mu_max, half, mortality).items<double>());
  auto state = pluss::make_series({5.0, 0.5, 0.5});
  for (int step = 0; step <= 60000; ++step) {
    if (step % 15000 == 0)
      out.writeln("t =", step * 0.01, " state =", state.items<double>());
    state = state.add(com::chemostat_rate(state, 0.2, 10.0, mu_max, half, mortality, yield).mul(0.01));
  }
}
```

Output

```text
R* = [0.5000, 0.3333]
t = 0.0000  state = [5.0000, 0.5000, 0.5000]
t = 150.0000  state = [0.3334, 0.0010, 4.8324]
t = 300.0000  state = [0.3333, 0.0000, 4.8333]
t = 450.0000  state = [0.3333, 0.0000, 4.8333]
t = 600.0000  state = [0.3333, 0.0000, 4.8333]
```
<!-- /example -->

## See Also

- [`com::r_star`](r_star.md) predicts the winner.
- [`com::invasion_growth_rate`](invasion_growth_rate.md) is the Lotka-Volterra counterpart.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="invasion_growth_rate.html">
    <span class="label">Previous</span>
    <span class="title">invasion_growth_rate</span>
  </a>
  <a class="next-link" href="r_star.html">
    <span class="label">Next</span>
    <span class="title">r_star</span>
  </a>
</div>
<!-- apiref:nav:end -->
