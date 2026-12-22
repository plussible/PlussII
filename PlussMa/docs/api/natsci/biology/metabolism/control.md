# Metabolic control analysis

Metabolic control analysis of a network at steady state: elasticities of the rates, conservation laws, the steady state for any rate law, the control coefficients of concentrations and fluxes over the reaction rates, and the response of the steady state to parameters.

```cpp
#include <pluss/ma.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
```

## Choosing a function

| Task | Function |
|---|---|
| Rate sensitivities to concentrations | [`ctl::elasticities`](control/elasticities.md) |
| Conserved moieties | [`ctl::conservation_laws`](control/conservation_laws.md) |
| Steady state of a rate law | [`ctl::steady_state`](control/steady_state.md) |
| Who controls the steady state | [`ctl::coefficients`](control/coefficients.md) |
| Response to a parameter | [`ctl::response`](control/response.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

control/elasticities
control/conservation_laws
control/coefficients
control/steady_state
control/response
```
<!-- apiref:toctree:end -->
