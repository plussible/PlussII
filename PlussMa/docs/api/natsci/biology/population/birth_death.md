# Birth-death populations

Demographic stochasticity: exact theory for populations of discrete individuals. It covers finite birth-death chains (generator, transient distribution, mean time to extinction, quasi-stationary distribution), the closed-form extinction probability of the linear process, the extinction probability of a branching process, and the count-based viability analysis (first-passage risk and the regression estimate of its parameters from a census series).

```cpp
#include <pluss/ma.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
```

## Choosing a function

| Task | Function |
|---|---|
| Rate matrix of a birth-death chain | [`bd::generator`](birth_death/generator.md) |
| Distribution of the size at time t | [`bd::transient`](birth_death/transient.md) |
| Expected time to extinction | [`bd::mean_time_to_extinction`](birth_death/mean_time_to_extinction.md) |
| Long-run conditional distribution | [`bd::quasi_stationary`](birth_death/quasi_stationary.md) |
| Extinction probability, linear process | [`bd::linear_extinction_probability`](birth_death/linear_extinction_probability.md) |
| Extinction probability, branching process | [`bd::ultimate_extinction`](birth_death/ultimate_extinction.md) |
| Risk of reaching a threshold from drift and variance | [`bd::quasi_extinction_cdf`](birth_death/quasi_extinction_cdf.md) |
| Drift and variance from census counts | [`bd::dennis_estimate`](birth_death/dennis_estimate.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

birth_death/generator
birth_death/transient
birth_death/mean_time_to_extinction
birth_death/quasi_stationary
birth_death/linear_extinction_probability
birth_death/ultimate_extinction
birth_death/quasi_extinction_cdf
birth_death/dennis_estimate
```
<!-- apiref:toctree:end -->
