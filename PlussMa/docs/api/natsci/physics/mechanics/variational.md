# Lagrangian and Hamiltonian mechanics

Mechanics from an energy function: the state of a system as coordinates with velocities or momenta, the equations of motion that follow from a Lagrangian or a Hamiltonian by automatic differentiation, and a symplectic step that follows the motion with the energy held close to its starting value.

```cpp
#include <pluss/ma.h>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
```

## Choosing a function

| Task | Function |
|---|---|
| A state with velocities | [`mechanics::make_tangent`](variational/make_tangent.md) |
| A state with momenta | [`mechanics::make_phase`](variational/make_phase.md) |
| Equations of motion from a Lagrangian | [`mechanics::lagrange`](variational/lagrange.md) |
| Equations of motion from a Hamiltonian | [`mechanics::hamiltonian`](variational/hamiltonian.md) |
| One symplectic step | [`mechanics::symplectic_step`](variational/symplectic_step.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

variational/make_tangent
variational/make_phase
variational/lagrange
variational/hamiltonian
variational/symplectic_step
```
<!-- apiref:toctree:end -->
