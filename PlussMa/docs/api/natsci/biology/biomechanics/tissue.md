# Soft tissue mechanics

Finite-strain mechanics of soft biological tissue. Incompressible hyperelastic strain-energy models (neo-Hookean, Mooney-Rivlin, Yeoh, Gent, Fung and Ogden), the stress of uniaxial and equibiaxial tension and simple shear, and the fibre-reinforced wall of an artery with fibre dispersion.

```cpp
#include <pluss/ma.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
```

## Choosing a function

| Task | Function |
|---|---|
| A rubber-like tissue with one modulus | [`tis::neo_hookean`](tissue/neo_hookean.md) |
| A tissue with two invariants | [`tis::mooney_rivlin`](tissue/mooney_rivlin.md) |
| Cubic strain energy | [`tis::yeoh`](tissue/yeoh.md) |
| Finite extensibility | [`tis::gent`](tissue/gent.md) |
| Exponential stiffening | [`tis::fung`](tissue/fung.md) |
| Stress in a tensile test | [`tis::uniaxial_stress`](tissue/uniaxial_stress.md) |
| Stress in a stretched membrane | [`tis::equibiaxial_stress`](tissue/equibiaxial_stress.md) |
| Shear and normal stress in shear | [`tis::simple_shear`](tissue/simple_shear.md) |
| Ogden material in tension | [`tis::ogden_uniaxial`](tissue/ogden_uniaxial.md) |
| Wall stress of an artery | [`tis::artery_stresses`](tissue/artery_stresses.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

tissue/neo_hookean
tissue/mooney_rivlin
tissue/yeoh
tissue/gent
tissue/fung
tissue/uniaxial_stress
tissue/equibiaxial_stress
tissue/simple_shear
tissue/ogden_uniaxial
tissue/artery_stresses
```
<!-- apiref:toctree:end -->
