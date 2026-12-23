# Compressible gas dynamics

Compressible flow of an ideal gas: the conserved state, the primitive variables read from it, viscous stress and heat flux, the rate of change and the stability limits, and the time steppers, on periodic grids and on box grids with boundary rules.

```cpp
#include <pluss/ma.h>

namespace gas = pluss::subsp::natsci::physics::fluids::gas;
```

## Choosing a function

| Task | Function |
|---|---|
| A gas state | [`gas::make`](gas/make.md) |
| Velocity | [`gas::velocity`](gas/velocity.md) |
| Pressure | [`gas::pressure`](gas/pressure.md) |
| Speed of sound | [`gas::sound`](gas/sound.md) |
| Temperature | [`gas::temperature`](gas/temperature.md) |
| Viscosity from Sutherland's law | [`gas::transport`](gas/transport.md) |
| Viscous stress | [`gas::stress`](gas/stress.md) |
| Heat flux | [`gas::heat_flux`](gas/heat_flux.md) |
| The rate of change | [`gas::rate`](gas/rate.md) |
| Stability limits | [`gas::limits`](gas/limits.md) |
| The largest stable step | [`gas::step_limit`](gas/step_limit.md) |
| One step | [`gas::step`](gas/step.md) |
| A fixed number of steps | [`gas::evolve`](gas/evolve.md) |
| Run to a time | [`gas::evolve_to`](gas/evolve_to.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

gas/make
gas/velocity
gas/pressure
gas/sound
gas/temperature
gas/transport
gas/stress
gas/heat_flux
gas/rate
gas/limits
gas/step_limit
gas/step
gas/evolve
gas/evolve_to
```
<!-- apiref:toctree:end -->
