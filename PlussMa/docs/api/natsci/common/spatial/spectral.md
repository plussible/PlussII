# Spectral tools on periodic grids

Fourier tools for periodic grids: the one-sided transform of a real field and its inverse, the eigenvalues of the discrete Laplacian on the spectrum, and a direct Poisson solver that needs no iteration.

```cpp
#include <pluss/ma.h>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
```

## Choosing a function

| Task | Function |
|---|---|
| Transform a real field | [`spectral::forward`](spectral/forward.md) |
| Transform back | [`spectral::inverse`](spectral/inverse.md) |
| Eigenvalues of the Laplacian | [`spectral::symbol`](spectral/symbol.md) |
| Solve the Poisson equation | [`spectral::solve`](spectral/solve.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

spectral/forward
spectral/inverse
spectral/symbol
spectral/solve
```
<!-- apiref:toctree:end -->
