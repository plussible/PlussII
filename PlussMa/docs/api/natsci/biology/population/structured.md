# Structured populations

Stage- and age-structured populations as matrices: building a Leslie matrix from vital rates, projecting a population forward, and reading the long-run growth rate, stable stage distribution, reproductive values, sensitivities and elasticities from the dominant eigenpair. Leading axes are independent lanes, so a batch of populations or parameter sets is analysed in one call.

```cpp
#include <pluss/ma.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
```

## Choosing a function

| Task | Function |
|---|---|
| Leslie matrix from fertilities and survivals | [`st::leslie`](structured/leslie.md) |
| Project a population forward | [`st::project`](structured/project.md) |
| Growth rate, stable distribution, reproductive values | [`st::dominant`](structured/dominant.md) |
| Effect of a vital rate on the growth rate | [`st::sensitivity`](structured/sensitivity.md) |
| Share of the growth rate carried by each transition | [`st::elasticity`](structured/elasticity.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

structured/leslie
structured/project
structured/dominant
structured/sensitivity
structured/elasticity
```
<!-- apiref:toctree:end -->
