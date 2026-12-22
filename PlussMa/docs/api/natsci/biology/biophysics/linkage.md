# Proton linkage

Proton linkage: how the binding of protons to a molecule shifts the equilibrium between two forms of it. The proton partition function of independent or polyprotic sites, the pH-dependent apparent constant of the interconversion, and the complex it gives when the ligand is depleted.

```cpp
#include <pluss/ma.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
```

## Choosing a function

| Task | Function |
|---|---|
| Partition function of independent sites | [`lk::ln_partition_independent`](linkage/ln_partition_independent.md) |
| Partition function from cumulative constants | [`lk::ln_partition_polyprotic`](linkage/ln_partition_polyprotic.md) |
| Apparent constant at a pH | [`lk::log10_apparent_constant`](linkage/log10_apparent_constant.md) |
| Complex at a fixed pH | [`lk::bound_complex`](linkage/bound_complex.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

linkage/ln_partition_independent
linkage/ln_partition_polyprotic
linkage/log10_apparent_constant
linkage/bound_complex
```
<!-- apiref:toctree:end -->
