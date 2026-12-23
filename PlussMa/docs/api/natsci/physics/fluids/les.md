# Large-eddy simulation

Large-eddy simulation: eddy-viscosity closures (Smagorinsky, WALE and the dynamic Smagorinsky model) for the incompressible solver, the subgrid dissipation they remove, and a time step that applies them.

```cpp
#include <pluss/ma.h>

namespace les = pluss::subsp::natsci::physics::fluids::les;
```

## Choosing a function

| Task | Function |
|---|---|
| The eddy viscosity of a flow | [`les::eddy_viscosity`](les/eddy_viscosity.md) |
| The energy removed by the model | [`les::sgs_dissipation`](les/sgs_dissipation.md) |
| One step with a closure | [`les::advance`](les/advance.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

les/eddy_viscosity
les/sgs_dissipation
les/advance
```
<!-- apiref:toctree:end -->
