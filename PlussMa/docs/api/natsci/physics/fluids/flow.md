# Incompressible flow

Incompressible flow on periodic and box grids: a flow state, the diagnostics of a velocity field, the momentum equation, the projection that keeps the flow free of divergence, and the time steppers that run it. Every function takes a `spatial::PeriodicGrid` or, with its `fluids::FlowBounds`, a `spatial::BoxGrid`.

```cpp
#include <pluss/ma.h>

namespace fluids = pluss::subsp::natsci::physics::fluids;
```

## Choosing a function

| Task | Function |
|---|---|
| A flow state | [`fluids::make_state`](flow/make_state.md) |
| How far from incompressible | [`fluids::div_report`](flow/div_report.md) |
| The convective term | [`fluids::flow_term`](flow/flow_term.md) |
| Strain, vorticity and stress | [`fluids::strain`](flow/strain.md) |
| Energy, enstrophy and dissipation | [`fluids::flow_stats`](flow/flow_stats.md) |
| The momentum equation | [`fluids::mom_rate`](flow/mom_rate.md) |
| Remove the divergence | [`fluids::project`](flow/project.md) |
| Choose a step | [`fluids::step_limit`](flow/step_limit.md) |
| One step | [`fluids::advance`](flow/advance.md) |
| A fixed number of steps | [`fluids::evolve`](flow/evolve.md) |
| Run to a time | [`fluids::evolve_to`](flow/evolve_to.md) |
| Run to a steady state | [`fluids::settle`](flow/settle.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

flow/make_state
flow/div_report
flow/flow_term
flow/strain
flow/vort
flow/stress
flow/flow_stats
flow/mom_rate
flow/project
flow/step_limit
flow/advance
flow/evolve
flow/evolve_to
flow/settle
```
<!-- apiref:toctree:end -->
