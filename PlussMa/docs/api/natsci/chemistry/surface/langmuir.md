# `surface::langmuir`

[Back to Adsorption and surface reactions](../surface.md)

Langmuir coverage of a surface with one kind of site.

## Signature

```cpp
pluss::Series surface::langmuir(
    const pluss::Series& pressure,
    const dynamics::Coeff& k);
```

## What It Does

The coverage {math}`\theta = KP/(1 + KP)` of a surface whose sites each hold one molecule, with no interaction between them, at the pressure {math}`P` with the binding constant {math}`K`. It is the fraction of sites that are occupied, from 0 at no pressure to 1 at a high one, and half at {math}`P = 1/K`. At low pressure it is {math}`KP`, Henry's law. Use [`surface::langmuir_competitive`](langmuir_competitive.md) where several gases compete for the same sites and [`surface::sips`](sips.md) or [`surface::freundlich`](freundlich.md) where the sites differ.

## Parameters

`pressure`
: The pressures, in any one unit, as a `Series` of any shape; none may be negative.

`k`
: The binding constant, the inverse of the unit of the pressure: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures). It may not be negative.

## Returns

The coverage as a `Series` of the shape of `pressure` (or of the broadcast shape when `k` is a `Series`), between 0 and 1.

## Errors

Raises `pluss::Error` (message beginning `natsci::surface::langmuir`) when a pressure or a binding constant is negative.

## Practical Examples

### Example 1

The coverage at six pressures for K = 2 per bar: half at P = 1/K = 0.5 bar, and close to full at 50 bar.

<!-- example: natsci/reference/surface/langmuir_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = pluss::series::make({0.0, 0.1, 0.5, 1.0, 5.0, 50.0});
  out.writeln("pressure =", flat(p));
  out.writeln("coverage =", flat(chemistry::surface::langmuir(p, 2.0)));
  out.writeln("K P / (1 + K P) =", flat(p.mul(2.0).div(p.mul(2.0).add(1.0))));
}
```

Output

```text
pressure = [0.0000, 0.1000, 0.5000, 1.0000, 5.0000, 50.0000]
coverage = [0.0000, 0.1667, 0.5000, 0.6667, 0.9091, 0.9901]
K P / (1 + K P) = [0.0000, 0.1667, 0.5000, 0.6667, 0.9091, 0.9901]
```
<!-- /example -->

### Example 2

At low pressure the coverage is {math}`KP`: the ratio of the coverage to {math}`KP` tends to 1.

<!-- example: natsci/reference/surface/langmuir_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto p = pluss::series::make({1e-1, 1e-2, 1e-3, 1e-4});
  const auto theta = chemistry::surface::langmuir(p, 3.0);
  out.writeln("coverage / (K P) =", flat(theta.div(p.mul(3.0))));
}
```

Output

```text
coverage / (K P) = [0.769231, 0.970874, 0.997009, 0.999700]
```
<!-- /example -->

### Example 3

A binding constant that depends on the temperature, {math}`K = K_0 e^{Q/RT}` with {math}`Q = 20` kJ/mol: the same pressure covers less of the surface when it is hotter. A `Series` as the constant gives one coverage per temperature.

<!-- example: natsci/reference/surface/langmuir_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = pluss::series::make({250.0, 300.0, 350.0, 400.0});
  const auto k = t.mul(gas_constant).reciprocal().mul(20000.0).exp().mul(1e-6);
  out.writeln("temperature =", flat(t));
  out.writeln("K (per Pa) =", flat(k));
  out.writeln("coverage at 1 kPa =", flat(chemistry::surface::langmuir(pluss::series::full({4}, 1000.0, f64), k)));
}
```

Output

```text
temperature = [250.0000, 300.0000, 350.0000, 400.0000]
K (per Pa) = [0.0151, 0.0030, 0.0010, 0.0004]
coverage at 1 kPa = [0.9378, 0.7522, 0.4912, 0.2903]
```
<!-- /example -->

### Example 4

A negative pressure, and a negative binding constant, are refused.

<!-- example: natsci/reference/surface/langmuir_4.cpp -->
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
  try {
    chemistry::surface::langmuir(pluss::series::make({-1.0, 2.0}), 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    chemistry::surface::langmuir(pluss::series::make({1.0, 2.0}), -1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::surface::langmuir: the pressure must not be negative
natsci::surface::langmuir: the binding constant must not be negative
```
<!-- /example -->

## See Also

- [`surface::langmuir_competitive`](langmuir_competitive.md) for several gases on one surface.
- [`surface::isosteric_heat`](isosteric_heat.md) for the heat of adsorption.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="langmuir_competitive.html">
    <span class="label">Next</span>
    <span class="title">langmuir_competitive</span>
  </a>
</div>
<!-- apiref:nav:end -->
