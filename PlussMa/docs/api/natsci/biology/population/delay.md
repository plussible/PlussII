# Delay models

Population models in which the growth rate depends on the state at an earlier time. A delay in crowding or in births turns a smooth approach to the equilibrium into oscillations once the delay passes a threshold, and this family gives the two classical models, the exact stability test for the linearised equation, and an integrator.

```cpp
#include <pluss/ma.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
```

## Choosing a function

| Task | Function |
|---|---|
| Evaluate the delayed logistic rate `r N (1 - N(t - tau) / K)` | [`delay::hutchinson_rate`](delay/hutchinson_rate.md) |
| Evaluate the blowfly rate `-d N + P N(t - tau) exp(-N(t - tau) / N0)` | [`delay::nicholson_rate`](delay/nicholson_rate.md) |
| Delay at which the logistic equilibrium becomes unstable | [`delay::hutchinson_critical_delay`](delay/hutchinson_critical_delay.md) |
| Equilibrium density of the blowfly model | [`delay::nicholson_equilibrium`](delay/nicholson_equilibrium.md) |
| Exact stability of `x' = -a x - b x(t - tau)` | [`delay::rightmost_root`](delay/rightmost_root.md) |
| Complex Lambert W, the tool behind that test | [`delay::lambert_w0_complex`](delay/lambert_w0_complex.md) |
| Step a delay equation forward in time | [`delay::integrate`](delay/integrate.md) |

The rate functions take `Series`, so a batch of populations or parameter sets is evaluated at once, and a parameter given as a `Series` varies by lane.

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

delay/hutchinson_rate
delay/nicholson_rate
delay/hutchinson_critical_delay
delay/nicholson_equilibrium
delay/lambert_w0_complex
delay/rightmost_root
delay/integrate
```
<!-- apiref:toctree:end -->
