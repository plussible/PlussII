# Species thermodynamics

Thermodynamic properties of gas species from seven-coefficient polynomials: heat capacity, enthalpy, entropy and Gibbs energy, per mole or per kilogram, for many species and temperatures in one call.

```cpp
#include <pluss/ma.h>

namespace thermo = pluss::subsp::natsci::physics::thermo;
```

## Choosing a function

| Task | Function |
|---|---|
| Molar properties of species | [`thermo::props`](species/props.md) |
| Properties of species per kilogram | [`thermo::mass_props`](species/mass_props.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

species/props
species/mass_props
```
<!-- apiref:toctree:end -->
