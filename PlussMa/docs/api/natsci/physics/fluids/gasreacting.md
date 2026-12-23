# Compressible reacting flow

Gas dynamics with chemical reactions on a periodic grid: the state of a reacting mixture built from the temperature and the composition or from the conserved variables, its temperature, pressure and speed of sound from the species' thermodynamic data, and the reaction source terms with a stiff integrator for the chemistry of a step.

```cpp
#include <pluss/ma.h>

namespace reacting = pluss::subsp::natsci::physics::fluids::gas::reacting;
```

## Choosing a function

| Task | Function |
|---|---|
| A state from temperature and composition | [`reacting::primitive`](gasreacting/primitive.md) |
| A state from conserved variables | [`reacting::from_conserved`](gasreacting/from_conserved.md) |
| Read the mass fractions | [`reacting::mass_fractions`](gasreacting/mass_fractions.md) |
| Velocity | [`reacting::velocity`](gasreacting/velocity.md) |
| Temperature | [`reacting::temperature`](gasreacting/temperature.md) |
| Pressure | [`reacting::pressure`](gasreacting/pressure.md) |
| Speed of sound | [`reacting::sound`](gasreacting/sound.md) |
| The reaction rates | [`reacting::source_rate`](gasreacting/source_rate.md) |
| Chemistry over a step | [`reacting::react`](gasreacting/react.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

gasreacting/primitive
gasreacting/from_conserved
gasreacting/mass_fractions
gasreacting/velocity
gasreacting/temperature
gasreacting/pressure
gasreacting/sound
gasreacting/source_rate
gasreacting/react
```
<!-- apiref:toctree:end -->
