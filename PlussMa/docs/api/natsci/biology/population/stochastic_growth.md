# Stochastic growth

Population growth in a fluctuating environment and with demographic noise. For density-independent growth under environmental noise it gives the growth rate of the log population and the lognormal moments of the density; a simulator for any growth model in log space, including the stochastic logistic model, with a bridge-corrected first-passage probability; and the exact extinction probability under demographic noise.

```cpp
#include <pluss/ma.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
```

## Choosing a function

| Task | Function |
|---|---|
| Growth rate of the log population | [`sg::stochastic_growth_rate`](stochastic_growth/stochastic_growth_rate.md) |
| Mean density under environmental noise | [`sg::lognormal_mean`](stochastic_growth/lognormal_mean.md) |
| Variance of the density | [`sg::lognormal_variance`](stochastic_growth/lognormal_variance.md) |
| Simulate log-population paths over many lanes | [`sg::simulate`](stochastic_growth/simulate.md) |
| Probability of falling below a barrier | [`sg::crossing_probability`](stochastic_growth/crossing_probability.md) |
| Extinction probability under demographic noise | [`sg::feller_extinction_probability`](stochastic_growth/feller_extinction_probability.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

stochastic_growth/stochastic_growth_rate
stochastic_growth/lognormal_mean
stochastic_growth/lognormal_variance
stochastic_growth/simulate
stochastic_growth/crossing_probability
stochastic_growth/feller_extinction_probability
```
<!-- apiref:toctree:end -->
