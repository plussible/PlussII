# Turing instability

Diffusion-driven (Turing) instability of a homogeneous steady state of a reaction-diffusion system: the conditions and the band of unstable wavenumbers for two species, the growth rate of each wavenumber, and the count of growing modes for any number of species.

```cpp
#include <pluss/ma.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
```

## Choosing a function

| Task | Function |
|---|---|
| Is a state Turing unstable | [`tur::turing_conditions`](turing/turing_conditions.md) |
| Growth rate of each wavenumber | [`tur::growth_rate`](turing/growth_rate.md) |
| Growing modes of a larger system | [`tur::unstable_modes`](turing/unstable_modes.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

turing/turing_conditions
turing/growth_rate
turing/unstable_modes
```
<!-- apiref:toctree:end -->
