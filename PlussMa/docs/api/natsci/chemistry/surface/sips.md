# `surface::sips`

[Back to Adsorption and surface reactions](../surface.md)

Sips (Langmuir-Freundlich) loading with a saturation.

## Signature

```cpp
pluss::Series surface::sips(
    const pluss::Series& pressure,
    const dynamics::Coeff& q_m,
    const dynamics::Coeff& k,
    const dynamics::Coeff& n);
```

## What It Does

The loading {math}`q = q_m (KP)^{1/n}/(1 + (KP)^{1/n})`: Freundlich behaviour at low pressure and the saturation {math}`q_m` at high pressure. With {math}`n = 1` it is {math}`q_m` times the Langmuir coverage; a larger {math}`n` widens the range of pressure over which the loading rises, as a surface with sites of many strengths does. The loading is {math}`q_m/2` at {math}`P = 1/K` for every {math}`n`.

## Parameters

`pressure`
: The pressures, a `Series` of any shape.

`q_m`
: The saturation loading: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`k`
: The binding constant, the inverse of the pressure unit: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`n`
: The heterogeneity exponent: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

## Returns

The loading as a `Series` of the shape of `pressure`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

With n = 1 the Sips loading is {math}`q_m` times the Langmuir coverage.

<!-- example: natsci/reference/surface/sips_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto p = pluss::series::make({0.1, 0.5, 2.0});
  out.writeln("Sips    =", flat(chemistry::surface::sips(p, 3.0, 2.0, 1.0)));
  out.writeln("3 theta =", flat(chemistry::surface::langmuir(p, 2.0).mul(3.0)));
}
```

Output

```text
Sips    = [0.50000, 1.50000, 2.40000]
3 theta = [0.50000, 1.50000, 2.40000]
```
<!-- /example -->

### Example 2

Half the saturation at P = 1/K whatever the exponent, and close to the saturation at a pressure of 1e6 times that, the more slowly the larger the exponent.

<!-- example: natsci/reference/surface/sips_2.cpp -->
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
  const auto n = pluss::series::make({1.0, 2.0, 4.0});
  const auto half = pluss::series::full({3}, 0.25, f64);
  const auto high = pluss::series::full({3}, 1e6, f64);
  out.writeln("loading at P = 1/K =", flat(chemistry::surface::sips(half, 5.0, 4.0, n)));
  out.writeln("loading at 1e6 =", flat(chemistry::surface::sips(high, 5.0, 4.0, n)));
}
```

Output

```text
loading at P = 1/K = [2.5000, 2.5000, 2.5000]
loading at 1e6 = [5.0000, 4.9975, 4.8906]
```
<!-- /example -->

### Example 3

At low pressure the loading follows the Freundlich law with the coefficient {math}`q_m K^{1/n}`.

<!-- example: natsci/reference/surface/sips_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto p = pluss::series::make({1e-6, 1e-5});
  const auto q = chemistry::surface::sips(p, 5.0, 4.0, 2.0);
  const auto f = chemistry::surface::freundlich(p, 5.0 * std::pow(4.0, 0.5), 2.0);
  out.writeln("Sips =", flat(q), " Freundlich =", flat(f));
}
```

Output

```text
Sips = [0.00998004, 0.03142403]  Freundlich = [0.01000000, 0.03162278]
```
<!-- /example -->

## See Also

- [`surface::langmuir`](langmuir.md) and [`surface::freundlich`](freundlich.md) are its two limits.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freundlich.html">
    <span class="label">Previous</span>
    <span class="title">freundlich</span>
  </a>
  <a class="next-link" href="temkin.html">
    <span class="label">Next</span>
    <span class="title">temkin</span>
  </a>
</div>
<!-- apiref:nav:end -->
