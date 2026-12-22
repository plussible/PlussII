# Haemodynamics

Arterial haemodynamics: lumped Windkessel loads, steady and pulsatile flow in a tube, Bessel functions of complex argument and pulse-wave speed. Every function takes `Series`, so batches of vessels, frequencies and parameter sets are evaluated at once.

```cpp
#include <pluss/ma.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
```

## Choosing a function

| Task | Function |
|---|---|
| Impedance of a two-element Windkessel | [`hemo::windkessel2_impedance`](hemodynamics/windkessel2_impedance.md) |
| Impedance of a three-element Windkessel | [`hemo::windkessel3_impedance`](hemodynamics/windkessel3_impedance.md) |
| Advance the Windkessel capacitor pressure in time | [`hemo::windkessel_capacitor_step`](hemodynamics/windkessel_capacitor_step.md) |
| Steady flow resistance of a tube | [`hemo::poiseuille_resistance`](hemodynamics/poiseuille_resistance.md) |
| Womersley number | [`hemo::womersley_number`](hemodynamics/womersley_number.md) |
| The complex flow amplitude of Womersley oscillating flow in a rigid tube | [`hemo::womersley_flow`](hemodynamics/womersley_flow.md) |
| The complex amplitude of the axial velocity at a relative radius in Womersley flow | [`hemo::womersley_velocity`](hemodynamics/womersley_velocity.md) |
| The complex wall shear stress amplitude in Womersley flow | [`hemo::womersley_wall_shear`](hemodynamics/womersley_wall_shear.md) |
| The Bessel functions `J0` and `J1` of complex argument | [`hemo::bessel_j01`](hemodynamics/bessel_j01.md) |
| The pulse-wave speed of a thin elastic tube | [`hemo::moens_korteweg`](hemodynamics/moens_korteweg.md) |
| The pulse-wave speed from the measured compliance of a vessel | [`hemo::bramwell_hill`](hemodynamics/bramwell_hill.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

hemodynamics/windkessel2_impedance
hemodynamics/windkessel3_impedance
hemodynamics/windkessel_capacitor_step
hemodynamics/poiseuille_resistance
hemodynamics/womersley_number
hemodynamics/womersley_flow
hemodynamics/womersley_velocity
hemodynamics/womersley_wall_shear
hemodynamics/bessel_j01
hemodynamics/moens_korteweg
hemodynamics/bramwell_hill
```
<!-- apiref:toctree:end -->
