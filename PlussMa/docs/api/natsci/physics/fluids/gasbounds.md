# Compressible flow boundary rules

Boundary rules for compressible flow in a box: walls (at rest or moving, insulating, at a temperature or with a heat flux), closed and open ends, inflow from a stagnation state or a prescribed flow, fixed and non-reflecting far-field states, a blend of two rules along a face, and the collection of the rules of all faces.

```cpp
#include <pluss/ma.h>

namespace gas = pluss::subsp::natsci::physics::fluids::gas;
```

## Choosing a function

| Task | Function |
|---|---|
| Slip wall or symmetry plane | [`gas::slip`](gasbounds/slip.md) |
| The primitive state on a face | [`gas::primitive`](gasbounds/primitive.md) |
| Hold a state | [`gas::fixed`](gasbounds/fixed.md) |
| Non-reflecting far field | [`gas::far`](gasbounds/far.md) |
| Outflow | [`gas::outlet`](gasbounds/outlet.md) |
| Wall, moving wall | [`gas::wall`](gasbounds/wall.md) |
| Wall at a temperature | [`gas::wall_temp`](gasbounds/wall_temp.md) |
| Wall with a heat flux | [`gas::wall_heat`](gasbounds/wall_heat.md) |
| Inflow | [`gas::inlet`](gasbounds/inlet.md) |
| Two rules along one face | [`gas::blend`](gasbounds/blend.md) |
| The rules of all faces | [`gas::bounds`](gasbounds/bounds.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

gasbounds/primitive
gasbounds/slip
gasbounds/fixed
gasbounds/far
gasbounds/outlet
gasbounds/wall
gasbounds/wall_temp
gasbounds/wall_heat
gasbounds/inlet
gasbounds/blend
gasbounds/bounds
```
<!-- apiref:toctree:end -->
