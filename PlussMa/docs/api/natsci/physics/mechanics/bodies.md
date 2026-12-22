# Gravitating bodies

Point masses attracting each other: the state of one or many systems of bodies, their centre of mass, momenta, energies and angular momentum, the gravitational acceleration, and the leapfrog step that follows the motion in time.

```cpp
#include <pluss/ma.h>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
```

## Choosing a function

| Task | Function |
|---|---|
| A system of bodies | [`mechanics::make`](bodies/make.md) |
| Momentum of each body | [`mechanics::momentum`](bodies/momentum.md) |
| Total momentum | [`mechanics::total_momentum`](bodies/total_momentum.md) |
| Total mass | [`mechanics::total_mass`](bodies/total_mass.md) |
| Centre of mass | [`mechanics::center`](bodies/center.md) |
| Velocity of the centre of mass | [`mechanics::center_speed`](bodies/center_speed.md) |
| Kinetic energy of each body | [`mechanics::kinetic_energy`](bodies/kinetic_energy.md) |
| Total kinetic energy | [`mechanics::total_kinetic`](bodies/total_kinetic.md) |
| Acceleration of each body | [`mechanics::gravity`](bodies/gravity.md) |
| Potential energy | [`mechanics::potential_energy`](bodies/potential_energy.md) |
| Total energy | [`mechanics::total_energy`](bodies/total_energy.md) |
| Angular momentum | [`mechanics::angular_momentum`](bodies/angular_momentum.md) |
| Move to the centre-of-mass frame | [`mechanics::shift_to_center`](bodies/shift_to_center.md) |
| A step under your own acceleration | [`mechanics::leapfrog`](bodies/leapfrog.md) |
| A step under mutual gravity | [`mechanics::gravity_step`](bodies/gravity_step.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

bodies/make
bodies/momentum
bodies/total_momentum
bodies/total_mass
bodies/center
bodies/center_speed
bodies/kinetic_energy
bodies/total_kinetic
bodies/gravity
bodies/potential_energy
bodies/total_energy
bodies/angular_momentum
bodies/shift_to_center
bodies/leapfrog
bodies/gravity_step
```
<!-- apiref:toctree:end -->
