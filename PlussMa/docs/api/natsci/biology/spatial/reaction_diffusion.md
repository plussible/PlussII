# Reaction-diffusion

Reaction-diffusion systems on one-, two- and three-dimensional grids of cell centres with periodic, no-flux or fixed-value boundaries: the grid, the Laplacian, and a Runge-Kutta integrator of `du/dt = D lap(u) + f(u)`, all batched over lanes and species.

```cpp
#include <pluss/ma.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
```

## Choosing a function

| Task | Function |
|---|---|
| Build the grid | [`sp::box`](reaction_diffusion/box.md) |
| Diffusion operator | [`sp::laplacian`](reaction_diffusion/laplacian.md) |
| Advance a system in time | [`sp::integrate`](reaction_diffusion/integrate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

reaction_diffusion/box
reaction_diffusion/laplacian
reaction_diffusion/integrate
```
<!-- apiref:toctree:end -->
