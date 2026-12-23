# Reynolds-averaged turbulence models

Reynolds-averaged turbulence models (Spalart-Allmaras and k-omega SST): the mean flow of a turbulent channel, the transported variables of a model, its eddy viscosity, and a time step coupled to it.

```cpp
#include <pluss/ma.h>

namespace rans = pluss::subsp::natsci::physics::fluids::rans;
```

## Choosing a function

| Task | Function |
|---|---|
| The turbulent channel | [`rans::solve_channel`](rans/solve_channel.md) |
| Starting values of the model variables | [`rans::initial_transport`](rans/initial_transport.md) |
| The eddy viscosity of a model | [`rans::eddy_viscosity`](rans/eddy_viscosity.md) |
| One coupled step | [`rans::advance`](rans/advance.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

rans/solve_channel
rans/initial_transport
rans/eddy_viscosity
rans/advance
```
<!-- apiref:toctree:end -->
