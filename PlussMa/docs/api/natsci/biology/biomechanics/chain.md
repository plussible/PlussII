# Chain dynamics

Planar serial multibody dynamics for limbs. An open chain of rigid links with revolute joints is fixed at the origin with gravity along `-y`. Inverse dynamics by the recursive Newton-Euler method, the mass matrix and bias forces, forward dynamics, forward kinematics, energies, and a Runge-Kutta simulation with torque feedback, all batched over lanes of time samples, subjects or parameter sets.

```cpp
#include <pluss/ma.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
```

## Choosing a function

| Task | Function |
|---|---|
| Define a limb | [`ch::make`](chain/make.md) |
| Torques for a given motion | [`ch::inverse_dynamics`](chain/inverse_dynamics.md) |
| Inertia matrix | [`ch::mass_matrix`](chain/mass_matrix.md) |
| Gravity, Coriolis and centrifugal torques | [`ch::bias_forces`](chain/bias_forces.md) |
| Accelerations from torques | [`ch::forward_dynamics`](chain/forward_dynamics.md) |
| Joint and centre-of-mass positions | [`ch::forward_kinematics`](chain/forward_kinematics.md) |
| Kinetic and potential energy | [`ch::energy`](chain/energy.md) |
| Simulate a motion | [`ch::simulate`](chain/simulate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

chain/make
chain/inverse_dynamics
chain/mass_matrix
chain/bias_forces
chain/forward_dynamics
chain/forward_kinematics
chain/energy
chain/simulate
```
<!-- apiref:toctree:end -->
