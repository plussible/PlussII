# Population maps

Discrete-time population maps `x_{t+1} = f(x_t)` and their dynamics: iteration, attractor samples for bifurcation diagrams, Lyapunov exponents, cycle detection, periodic points with their multipliers, and superstable parameters of the period-doubling cascade. The maps themselves are `maps::logistic`, `maps::ricker`, `maps::beverton_holt`, `maps::hassell` and `maps::maynard_smith_slatkin`, each with a `_derivative` companion for the Lyapunov exponent and Newton steps; any callable on `Series` works. Every function runs all lanes at once, so a parameter sweep is one call.

```cpp
#include <pluss/ma.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
```

## Choosing a function

| Task | Function |
|---|---|
| Advance a map a fixed number of steps | [`maps::iterate`](maps/iterate.md) |
| Sample the long-run states for a bifurcation diagram | [`maps::attractor`](maps/attractor.md) |
| Measure sensitivity to initial conditions | [`maps::lyapunov`](maps/lyapunov.md) |
| Read the period off a sampled orbit | [`maps::detect_period`](maps/detect_period.md) |
| Find a cycle point and its multiplier | [`maps::periodic_point`](maps/periodic_point.md) |
| Parameter of a superstable cycle | [`maps::superstable_parameter`](maps/superstable_parameter.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

maps/iterate
maps/attractor
maps/lyapunov
maps/detect_period
maps/periodic_point
maps/superstable_parameter
```
<!-- apiref:toctree:end -->
