# Step-growth polymerization

Step-growth polymerization: the conversion of a second-order reaction, the rates of a reversible condensation that gives off a small molecule, and the sol and gel fractions of a branched polymer.

```cpp
#include <pluss/ma.h>

namespace step_growth = pluss::subsp::natsci::chemistry::step_growth;
```

## Choosing a function

| Task | Function |
|---|---|
| Conversion over time | [`step_growth::conversion_second_order`](step_growth/conversion_second_order.md) |
| Reversible condensation | [`step_growth::reversible_rates`](step_growth/reversible_rates.md) |
| Sol and gel | [`step_growth::sol_gel`](step_growth/sol_gel.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

step_growth/conversion_second_order
step_growth/reversible_rates
step_growth/sol_gel
```
<!-- apiref:toctree:end -->
