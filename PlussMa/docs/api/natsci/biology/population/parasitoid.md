# Host-parasitoid models

Host-parasitoid and coupled-patch models in discrete time. The Nicholson-Bailey model, its density-dependent and aggregated variants, their interior equilibria, the stability test by the Jacobian and the dominant eigenvalue modulus, and a ring of patches with local growth and diffusive dispersal with a measure of synchrony.

```cpp
#include <pluss/ma.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
```

## Choosing a function

| Task | Function |
|---|---|
| Random search by parasitoids | [`par::nicholson_bailey`](parasitoid/nicholson_bailey.md) |
| Host density dependence | [`par::beddington`](parasitoid/beddington.md) |
| Aggregated attacks | [`par::negative_binomial`](parasitoid/negative_binomial.md) |
| Nicholson-Bailey fixed point | [`par::nicholson_bailey_equilibrium`](parasitoid/nicholson_bailey_equilibrium.md) |
| Aggregation fixed point | [`par::negative_binomial_equilibrium`](parasitoid/negative_binomial_equilibrium.md) |
| Jacobian of a map | [`par::jacobian`](parasitoid/jacobian.md) |
| Stability radius of a 2x2 matrix | [`par::spectral_radius`](parasitoid/spectral_radius.md) |
| Patches on a ring | [`par::ring_step`](parasitoid/ring_step.md) |
| How alike patches are | [`par::synchrony`](parasitoid/synchrony.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

parasitoid/nicholson_bailey
parasitoid/beddington
parasitoid/negative_binomial
parasitoid/nicholson_bailey_equilibrium
parasitoid/negative_binomial_equilibrium
parasitoid/jacobian
parasitoid/spectral_radius
parasitoid/ring_step
parasitoid/synchrony
```
<!-- apiref:toctree:end -->
