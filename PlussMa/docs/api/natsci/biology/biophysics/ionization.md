# Ionization

Acid-base ionization of molecules with many ionizable groups, batched over molecules and pH values: net charge, buffer capacity and isoelectric point from the pK values of the groups, and the group tables of protein sequences.

```cpp
#include <pluss/ma.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
```

## Choosing a function

| Task | Function |
|---|---|
| Net charge at a pH | [`ion::charge`](ionization/charge.md) |
| Buffering strength at a pH | [`ion::buffer_capacity`](ionization/buffer_capacity.md) |
| Isoelectric point | [`ion::isoelectric_point`](ionization/isoelectric_point.md) |
| Groups of a protein sequence | [`ion::protein_groups`](ionization/protein_groups.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

ionization/charge
ionization/buffer_capacity
ionization/isoelectric_point
ionization/protein_groups
```
<!-- apiref:toctree:end -->
