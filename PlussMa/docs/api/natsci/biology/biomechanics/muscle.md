# Hill-type muscle

A Hill-type muscle-tendon unit in closed form: the active force-length, passive force-length, force-velocity and tendon force-length curves, activation dynamics, the isometric force of a unit held at a fixed length, and a Runge-Kutta simulation of activation and tendon force through time. All of it is batched over lanes of muscles, activations, lengths and time points, and the smooth curves of the Millard family can replace the closed forms.

```cpp
#include <pluss/ma.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
```

## Choosing a function

| Task | Function |
|---|---|
| Active force against fibre length | [`mus::active_force_length`](muscle/active_force_length.md) |
| Passive stretch force | [`mus::passive_force_length`](muscle/passive_force_length.md) |
| Force against fibre velocity | [`mus::force_velocity`](muscle/force_velocity.md) |
| Tendon force against length | [`mus::tendon_force_length`](muscle/tendon_force_length.md) |
| How activation follows excitation | [`mus::activation_rate`](muscle/activation_rate.md) |
| Force at a fixed length | [`mus::isometric_equilibrium`](muscle/isometric_equilibrium.md) |
| Simulate activation and force | [`mus::simulate`](muscle/simulate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

muscle/active_force_length
muscle/passive_force_length
muscle/force_velocity
muscle/tendon_force_length
muscle/activation_rate
muscle/isometric_equilibrium
muscle/simulate
```
<!-- apiref:toctree:end -->
