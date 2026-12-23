# Crystallization

Crystallization: classical nucleation theory (the critical nucleus, its barrier and the rate of nucleation), Johnson-Mehl-Avrami-Kolmogorov transformation kinetics and their fit, and the continuous mixed-suspension crystallizer in its moment form, its closed-form steady state and its full size distribution.

```cpp
#include <pluss/ma.h>

namespace cr = pluss::subsp::natsci::chemistry::crystallization;
```

## Choosing a function

| Task | Function |
|---|---|
| Size of the critical nucleus | [`cr::critical_radius`](crystallization/critical_radius.md) |
| Barrier of nucleation | [`cr::nucleation_barrier`](crystallization/nucleation_barrier.md) |
| Rate of nucleation | [`cr::nucleation_rate`](crystallization/nucleation_rate.md) |
| Transformed fraction | [`cr::jmak_fraction`](crystallization/jmak_fraction.md) |
| Rate constant from nucleation and growth | [`cr::jmak_constant_nucleation_3d`](crystallization/jmak_constant_nucleation_3d.md) |
| Fit the Avrami plot | [`cr::avrami_fit`](crystallization/avrami_fit.md) |
| Rates of the moment equations | [`cr::moment_rate`](crystallization/moment_rate.md) |
| Steady state of a crystallizer | [`cr::steady_state`](crystallization/steady_state.md) |
| Moments of the steady state | [`cr::steady_moment`](crystallization/steady_moment.md) |
| Steady size distribution | [`cr::exponential_density`](crystallization/exponential_density.md) |
| Rates of the size distribution | [`cr::pbe_rate`](crystallization/pbe_rate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

crystallization/critical_radius
crystallization/nucleation_barrier
crystallization/nucleation_rate
crystallization/jmak_fraction
crystallization/jmak_constant_nucleation_3d
crystallization/avrami_fit
crystallization/moment_rate
crystallization/steady_state
crystallization/steady_moment
crystallization/exponential_density
crystallization/pbe_rate
```
<!-- apiref:toctree:end -->
