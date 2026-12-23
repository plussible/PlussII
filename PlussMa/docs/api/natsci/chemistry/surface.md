# Adsorption and surface reactions

Adsorption and heterogeneous catalysis: the Langmuir, Freundlich, Sips, Temkin and BET isotherms, the BET fit and the surface area it gives, the isosteric heat of adsorption, and the rates of surface reactions between adsorbed species and between an adsorbed and a gas-phase species.

```cpp
#include <pluss/ma.h>

namespace surface = pluss::subsp::natsci::chemistry;
```

## Choosing a function

| Task | Function |
|---|---|
| Coverage of one kind of site | [`surface::langmuir`](surface/langmuir.md) |
| Several gases on one surface | [`surface::langmuir_competitive`](surface/langmuir_competitive.md) |
| Loading on a heterogeneous surface | [`surface::freundlich`](surface/freundlich.md) |
| Loading with saturation | [`surface::sips`](surface/sips.md) |
| Coverage at middle range | [`surface::temkin`](surface/temkin.md) |
| Multilayer loading | [`surface::bet`](surface/bet.md) |
| Monolayer from loadings | [`surface::bet_fit`](surface/bet_fit.md) |
| Surface area | [`surface::specific_surface_area`](surface/specific_surface_area.md) |
| Heat of adsorption | [`surface::isosteric_heat`](surface/isosteric_heat.md) |
| Two adsorbed species react | [`surface::langmuir_hinshelwood_rate`](surface/langmuir_hinshelwood_rate.md) |
| Adsorbed and gas-phase species react | [`surface::eley_rideal_rate`](surface/eley_rideal_rate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

surface/langmuir
surface/langmuir_competitive
surface/freundlich
surface/sips
surface/temkin
surface/bet
surface/bet_fit
surface/specific_surface_area
surface/isosteric_heat
surface/langmuir_hinshelwood_rate
surface/eley_rideal_rate
```
<!-- apiref:toctree:end -->
