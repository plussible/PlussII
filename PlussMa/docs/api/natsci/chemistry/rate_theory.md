# Rate theory

Rate theories: the partition functions of translation, rotation and vibration, transition-state theory with its tunnelling corrections and the Eyring analysis, collision theory, and unimolecular reactions in RRKM theory with the strong-collision and weak-collision treatments of the pressure dependence, with the densities of states and the hindered internal rotor.

```cpp
#include <pluss/ma.h>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
```

## Choosing a function

| Task | Function |
|---|---|
| Translational partition function | [`rt::translational_per_volume`](rate_theory/translational_per_volume.md) |
| Rotational partition function of a linear molecule | [`rt::rotational_linear`](rate_theory/rotational_linear.md) |
| Rotational partition function of a non-linear molecule | [`rt::rotational_nonlinear`](rate_theory/rotational_nonlinear.md) |
| Vibrational partition function | [`rt::vibrational`](rate_theory/vibrational.md) |
| Rate from a free energy | [`rt::eyring_rate`](rate_theory/eyring_rate.md) |
| Rate from partition functions | [`rt::tst_rate`](rate_theory/tst_rate.md) |
| Wigner correction | [`rt::wigner`](rate_theory/wigner.md) |
| Tunnelling through an Eckart barrier | [`rt::eckart_transmission`](rate_theory/eckart_transmission.md) |
| Thermal tunnelling correction | [`rt::eckart`](rate_theory/eckart.md) |
| Eyring analysis | [`rt::eyring_fit`](rate_theory/eyring_fit.md) |
| Collision theory | [`rt::collision_rate`](rate_theory/collision_rate.md) |
| Density of vibrational states | [`rt::beyer_swinehart`](rate_theory/beyer_swinehart.md) |
| Microcanonical rates | [`rt::rrkm`](rate_theory/rrkm.md) |
| High-pressure limit | [`rt::high_pressure_limit`](rate_theory/high_pressure_limit.md) |
| Strong-collision pressure dependence | [`rt::strong_collision`](rate_theory/strong_collision.md) |
| Hindered rotor levels | [`rt::hindered_rotor_levels`](rate_theory/hindered_rotor_levels.md) |
| Hindered rotor partition function | [`rt::hindered_rotor_partition`](rate_theory/hindered_rotor_partition.md) |
| Weak-collision master equation | [`rt::master_equation`](rate_theory/master_equation.md) |
| Weak-collision rate | [`rt::weak_collision`](rate_theory/weak_collision.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

rate_theory/translational_per_volume
rate_theory/rotational_linear
rate_theory/rotational_nonlinear
rate_theory/vibrational
rate_theory/eyring_rate
rate_theory/tst_rate
rate_theory/wigner
rate_theory/eckart_transmission
rate_theory/eckart
rate_theory/eyring_fit
rate_theory/collision_rate
rate_theory/beyer_swinehart
rate_theory/rrkm
rate_theory/high_pressure_limit
rate_theory/strong_collision
rate_theory/hindered_rotor_levels
rate_theory/hindered_rotor_partition
rate_theory/master_equation
rate_theory/weak_collision
```
<!-- apiref:toctree:end -->
