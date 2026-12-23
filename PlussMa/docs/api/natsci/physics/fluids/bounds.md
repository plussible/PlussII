# Flow boundary conditions

Boundary conditions of a flow in a box: walls that stick or slide, openings with a given velocity or a given pressure, and the collection of one rule for every face that the box-grid functions take.

```cpp
#include <pluss/ma.h>

namespace fluids = pluss::subsp::natsci::physics::fluids;
```

## Choosing a function

| Task | Function |
|---|---|
| A wall that sticks or moves | [`fluids::no_slip`](bounds/no_slip.md) |
| A wall that slides | [`fluids::free_slip`](bounds/free_slip.md) |
| An opening with a given velocity | [`fluids::inlet`](bounds/inlet.md) |
| An opening with a given pressure | [`fluids::outlet`](bounds/outlet.md) |
| All faces of a box | [`fluids::flow_bounds`](bounds/flow_bounds.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

bounds/no_slip
bounds/free_slip
bounds/inlet
bounds/outlet
bounds/flow_bounds
```
<!-- apiref:toctree:end -->
