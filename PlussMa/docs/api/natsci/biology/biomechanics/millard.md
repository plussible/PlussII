# Smooth muscle curves

Smooth muscle curves built from quintic Bezier pieces. The active force-length, force-velocity, passive force-length and tendon force-length curves each have continuous value, slope and curvature, and are packaged with their inverses so that the muscle functions run with them in place of the closed-form curves.

```cpp
#include <pluss/ma.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
```

## Choosing a function

| Task | Function |
|---|---|
| Active force against fibre length | [`ml::active_force_length`](millard/active_force_length.md) |
| Force against fibre velocity | [`ml::force_velocity`](millard/force_velocity.md) |
| Passive stretch force | [`ml::passive_force_length`](millard/passive_force_length.md) |
| Tendon force against length | [`ml::tendon_force_length`](millard/tendon_force_length.md) |
| All four curves for the muscle functions | [`ml::curves`](millard/curves.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

millard/active_force_length
millard/force_velocity
millard/passive_force_length
millard/tendon_force_length
millard/curves
```
<!-- apiref:toctree:end -->
