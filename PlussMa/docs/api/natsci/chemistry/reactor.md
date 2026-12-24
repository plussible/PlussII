# Reactor paths

The state of a closed reacting vessel through time, and the ignition delay read from it.

```cpp
#include <pluss/ma.h>

namespace reactor = pluss::subsp::natsci::chemistry::reactor;
```

## Choosing a function

| Task | Function |
|---|---|
| States of a vessel at a list of times | [`reactor::trajectory`](reactor/trajectory.md) |
| Time of the steepest rise of a sampled path | [`reactor::max_slope_time`](reactor/max_slope_time.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

reactor/trajectory
reactor/max_slope_time
```
<!-- apiref:toctree:end -->
