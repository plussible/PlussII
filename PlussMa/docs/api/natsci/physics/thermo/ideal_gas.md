# The ideal gas

The ideal gas: the pressure, volume, temperature and amount relations, the gas constant, heat capacities and the speed of sound of a calorically perfect gas, the first law of thermodynamics, and the heat, work and stored energy along constant-volume, constant-pressure, isothermal and adiabatic paths.

```cpp
#include <pluss/ma.h>

namespace thermo = pluss::subsp::natsci::physics::thermo;
```

## Choosing a function

| Task | Function |
|---|---|
| Pressure from amount, temperature and volume | [`thermo::pressure`](ideal_gas/pressure.md) |
| Volume of a gas | [`thermo::volume`](ideal_gas/volume.md) |
| Temperature of a gas | [`thermo::temp`](ideal_gas/temp.md) |
| Amount of a gas | [`thermo::moles`](ideal_gas/moles.md) |
| Specific gas constant of a gas | [`thermo::gas_const`](ideal_gas/gas_const.md) |
| Density of a gas | [`thermo::density`](ideal_gas/density.md) |
| Heat capacity at constant volume | [`thermo::cv`](ideal_gas/cv.md) |
| Heat capacity at constant pressure | [`thermo::cp`](ideal_gas/cp.md) |
| Heat ratio | [`thermo::heat_ratio`](ideal_gas/heat_ratio.md) |
| Energy per kilogram | [`thermo::energy`](ideal_gas/energy.md) |
| Enthalpy per kilogram | [`thermo::enthalpy`](ideal_gas/enthalpy.md) |
| Speed of sound | [`thermo::sound_speed`](ideal_gas/sound_speed.md) |
| Compressibility | [`thermo::kappa`](ideal_gas/kappa.md) |
| Expansion coefficient | [`thermo::beta`](ideal_gas/beta.md) |
| Stored energy from heat and work | [`thermo::delta_e`](ideal_gas/delta_e.md) |
| Heat from stored energy and work | [`thermo::heat_in`](ideal_gas/heat_in.md) |
| Work from heat and stored energy | [`thermo::work_out`](ideal_gas/work_out.md) |
| Work along any pressure law | [`thermo::pv_work`](ideal_gas/pv_work.md) |
| Heat the gas at constant volume | [`thermo::iso_v`](ideal_gas/iso_v.md) |
| Heat the gas at constant pressure | [`thermo::iso_p`](ideal_gas/iso_p.md) |
| Expand or compress at constant temperature | [`thermo::iso_t`](ideal_gas/iso_t.md) |
| Expand or compress with no heat flow | [`thermo::iso_s`](ideal_gas/iso_s.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

ideal_gas/pressure
ideal_gas/volume
ideal_gas/temp
ideal_gas/moles
ideal_gas/gas_const
ideal_gas/density
ideal_gas/cv
ideal_gas/cp
ideal_gas/heat_ratio
ideal_gas/energy
ideal_gas/enthalpy
ideal_gas/sound_speed
ideal_gas/kappa
ideal_gas/beta
ideal_gas/delta_e
ideal_gas/heat_in
ideal_gas/work_out
ideal_gas/pv_work
ideal_gas/iso_v
ideal_gas/iso_p
ideal_gas/iso_t
ideal_gas/iso_s
```
<!-- apiref:toctree:end -->
