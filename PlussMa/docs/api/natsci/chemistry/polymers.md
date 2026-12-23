# Polymers

Polymers: the averages of a chain-length distribution, the composition of a copolymer, the coexisting phases of a polymer solution and the force-extension curve of a stiff chain.

```cpp
#include <pluss/ma.h>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
```

## Choosing a function

| Task | Function |
|---|---|
| Averages of a chain-length distribution | [`polymers::molecular_weights`](polymers/molecular_weights.md) |
| Copolymer composition | [`polymers::mayo_lewis`](polymers/mayo_lewis.md) |
| Phases of a polymer solution | [`polymers::fh_binodal`](polymers/fh_binodal.md) |
| Force on a stretched chain | [`polymers::wlc_force`](polymers/wlc_force.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

polymers/molecular_weights
polymers/mayo_lewis
polymers/fh_binodal
polymers/wlc_force
```
<!-- apiref:toctree:end -->
