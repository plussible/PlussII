# Quantum dynamics

Quantum dynamics: the evolution operator of a Hamiltonian, the Schrodinger equation for a state (constant, time-dependent and sparse Hamiltonians), noise channels from Kraus operators, and the Lindblad master equation for open systems.

```cpp
#include <pluss/ma.h>

namespace quantum = pluss::subsp::natsci::physics::quantum;
```

## Choosing a function

| Task | Function |
|---|---|
| Evolution operator | [`quantum::unitary`](evolution/unitary.md) |
| Evolve a state | [`quantum::schrod`](evolution/schrod.md) |
| A noise channel | [`quantum::channel`](evolution/channel.md) |
| Evolve with dissipation | [`quantum::lindblad`](evolution/lindblad.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

evolution/unitary
evolution/schrod
evolution/channel
evolution/lindblad
```
<!-- apiref:toctree:end -->
