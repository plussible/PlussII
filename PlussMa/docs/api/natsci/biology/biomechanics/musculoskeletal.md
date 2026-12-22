# Muscle-driven limbs

A muscle-driven limb. Hill-type muscle-tendon units act on a planar chain through joint-angle-dependent moment arms: moment arms and muscle-tendon lengths and velocities from the joint angles, joint torques from the tendon forces, a consistent resting state, and the coupled equations of motion of limb and muscles with their Runge-Kutta integration.

```cpp
#include <pluss/ma.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
```

## Choosing a function

| Task | Function |
|---|---|
| Moment arms that do not change | [`ms::constant_arms`](musculoskeletal/constant_arms.md) |
| Moment arms at a posture | [`ms::moment_arms`](musculoskeletal/moment_arms.md) |
| Muscle lengths from joint angles | [`ms::muscle_tendon_length`](musculoskeletal/muscle_tendon_length.md) |
| Muscle velocities from joint velocities | [`ms::muscle_tendon_velocity`](musculoskeletal/muscle_tendon_velocity.md) |
| Joint torques from muscle forces | [`ms::joint_torques`](musculoskeletal/joint_torques.md) |
| A consistent resting state | [`ms::equilibrium_state`](musculoskeletal/equilibrium_state.md) |
| The coupled right-hand side | [`ms::rate`](musculoskeletal/rate.md) |
| Simulate a movement | [`ms::simulate`](musculoskeletal/simulate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

musculoskeletal/constant_arms
musculoskeletal/moment_arms
musculoskeletal/muscle_tendon_length
musculoskeletal/muscle_tendon_velocity
musculoskeletal/joint_torques
musculoskeletal/equilibrium_state
musculoskeletal/rate
musculoskeletal/simulate
```
<!-- apiref:toctree:end -->
