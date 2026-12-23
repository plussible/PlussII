# `surface::specific_surface_area`

[Back to Adsorption and surface reactions](../surface.md)

Surface area per mass from the monolayer loading.

## Signature

```cpp
pluss::Series surface::specific_surface_area(
    const pluss::Series& monolayer_mol_per_kg,
    double cross_section_m2);
```

## What It Does

The area of a solid per unit mass, {math}`a = q_m N_A \sigma`, from the loading of a complete monolayer {math}`q_m` (in mol/kg) and the area {math}`\sigma` that one adsorbed molecule covers (in m²). For nitrogen at 77 K, {math}`\sigma = 0.162` nm². Divide by 1000 for m²/g.

## Parameters

`monolayer_mol_per_kg`
: The monolayer loading, in mol per kg of solid: a `Series` of any shape, one value per sample, for instance the `monolayer` of [`surface::bet_fit`](bet_fit.md).

`cross_section_m2`
: The area of one molecule, in m².

## Returns

The specific surface area as a `Series` of the shape of the monolayer loading, in m² per kg.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

2 mol of nitrogen per kg for a monolayer, with 0.162 nm² per molecule: about 195 m² per gram.

<!-- example: natsci/reference/surface/specific_surface_area_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto area = chemistry::surface::specific_surface_area(pluss::series::make({2.0}), 0.162e-18);
  out.writeln("area (m^2/kg) =", flat(area)[0], " per gram =", flat(area)[0] / 1000.0);
}
```

Output

```text
area (m^2/kg) = 195117.4  per gram = 195.1
```
<!-- /example -->

### Example 2

Three samples in one call: the area is proportional to the monolayer loading.

<!-- example: natsci/reference/surface/specific_surface_area_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto qm = pluss::series::make({0.5, 1.0, 2.0});
  const auto area = chemistry::surface::specific_surface_area(qm, 0.162e-18);
  out.writeln("area per gram =", flat(area.div(1000.0)));
}
```

Output

```text
area per gram = [48.78, 97.56, 195.12]
```
<!-- /example -->

### Example 3

From an isotherm to an area: the fit of a BET isotherm gives the monolayer loading, and the area follows.

<!-- example: natsci/reference/surface/specific_surface_area_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto x = pluss::series::make({0.05, 0.1, 0.15, 0.2, 0.25, 0.3});
  const auto q = chemistry::surface::bet(x, 80.0).mul(3.2);
  const auto fit = chemistry::surface::bet_fit(x, q);
  const auto area = chemistry::surface::specific_surface_area(fit.monolayer, 0.162e-18);
  out.writeln("monolayer =", fit.monolayer.item<double>(), " area per gram =", area.item<double>() / 1000.0);
}
```

Output

```text
monolayer = 3.200  area per gram = 312.188
```
<!-- /example -->

## See Also

- [`surface::bet_fit`](bet_fit.md) gives the monolayer loading.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bet_fit.html">
    <span class="label">Previous</span>
    <span class="title">bet_fit</span>
  </a>
  <a class="next-link" href="isosteric_heat.html">
    <span class="label">Next</span>
    <span class="title">isosteric_heat</span>
  </a>
</div>
<!-- apiref:nav:end -->
