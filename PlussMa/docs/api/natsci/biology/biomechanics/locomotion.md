# Legged locomotion

Legged-locomotion templates. The spring-loaded inverted pendulum for running and hopping, stepped from one flight apex to the next with stance integrated by Runge-Kutta, and the linear inverted pendulum for walking, with exact closed forms for its state, its capture point and the time to reach a position.

```cpp
#include <pluss/ma.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
```

## Choosing a function

| Task | Function |
|---|---|
| One apex-to-apex running step | [`loc::slip_apex_map`](locomotion/slip_apex_map.md) |
| Walking pendulum state at a time | [`loc::lipm_state`](locomotion/lipm_state.md) |
| Where to place the foot | [`loc::lipm_capture_point`](locomotion/lipm_capture_point.md) |
| When the pendulum reaches a position | [`loc::lipm_time_to_position`](locomotion/lipm_time_to_position.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

locomotion/slip_apex_map
locomotion/lipm_state
locomotion/lipm_capture_point
locomotion/lipm_time_to_position
```
<!-- apiref:toctree:end -->
