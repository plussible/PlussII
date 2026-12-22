# Growth laws

Single-species growth laws: unlimited exponential growth, logistic and Gompertz growth to a carrying capacity, and the theta-logistic rate. The closed forms give the density at any time directly, and every function takes `Series`, so a batch of populations or parameter sets is evaluated at once.

```cpp
#include <pluss/ma.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
```

## Choosing a function

| Task | Function |
|---|---|
| Density under unlimited growth | [`growth::exponential`](growth/exponential.md) |
| Density under logistic growth | [`growth::logistic`](growth/logistic.md) |
| Density under Gompertz growth | [`growth::gompertz`](growth/gompertz.md) |
| Growth rate with a shaped crowding term | [`growth::theta_logistic_rate`](growth/theta_logistic_rate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

growth/exponential
growth/logistic
growth/gompertz
growth/theta_logistic_rate
```
<!-- apiref:toctree:end -->
