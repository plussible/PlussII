# Compressible flow of a mixture

Gas dynamics of a mixture of species on a periodic grid: the gas state joined to the partial density of every species, the diffusion of the species with the mixture-averaged coefficients of the transport data, and the time steppers that carry both, with the species kept between zero and one.

```cpp
#include <pluss/ma.h>

namespace species = pluss::subsp::natsci::physics::fluids::gas::species;
```

## Choosing a function

| Task | Function |
|---|---|
| A mixture state from fractions | [`species::make`](gasspecies/make.md) |
| A mixture state from partial densities | [`species::from_density`](gasspecies/from_density.md) |
| Read the mass fractions | [`species::mass_fractions`](gasspecies/mass_fractions.md) |
| The diffusive mass flux | [`species::diffusive_flux`](gasspecies/diffusive_flux.md) |
| The rate of change | [`species::rate`](gasspecies/rate.md) |
| Stability limits | [`species::limits`](gasspecies/limits.md) |
| One step | [`species::step`](gasspecies/step.md) |
| A fixed number of steps | [`species::evolve`](gasspecies/evolve.md) |
| Run to a time | [`species::evolve_to`](gasspecies/evolve_to.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

gasspecies/make
gasspecies/from_density
gasspecies/mass_fractions
gasspecies/diffusive_flux
gasspecies/rate
gasspecies/limits
gasspecies/step
gasspecies/evolve
gasspecies/evolve_to
```
<!-- apiref:toctree:end -->
