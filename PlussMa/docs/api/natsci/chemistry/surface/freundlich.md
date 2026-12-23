# `surface::freundlich`

[Back to Adsorption and surface reactions](../surface.md)

Freundlich loading on a heterogeneous surface.

## Signature

```cpp
pluss::Series surface::freundlich(
    const pluss::Series& pressure,
    const dynamics::Coeff& k,
    const dynamics::Coeff& n);
```

## What It Does

The empirical loading {math}`q = KP^{1/n}`, which grows as a power of the pressure without a limit: it describes adsorption on surfaces with sites of many strengths over a middle range of pressure. The exponent {math}`1/n` is the slope on a log-log plot; {math}`n = 1` is linear. Because it has no saturation it fails at both ends; [`surface::sips`](sips.md) joins it to saturation.

## Parameters

`pressure`
: The pressures, a `Series` of any shape.

`k`
: The coefficient {math}`K`, in the unit of the loading per pressure to the power {math}`1/n`: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`n`
: The exponent denominator, greater than one for the usual concave isotherm: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

## Returns

The loading as a `Series` of the shape of `pressure`.

## Errors

Raises no error of its own. A negative pressure gives a value that is not a number.

## Practical Examples

### Example 1

With n = 2 the loading is {math}`K\sqrt P`: four times the pressure gives twice the loading, and the log-log slope is 1/2.

<!-- example: natsci/reference/surface/freundlich_1.cpp -->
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
  const auto p = pluss::series::make({1.0, 4.0, 16.0});
  const auto q = chemistry::surface::freundlich(p, 3.0, 2.0);
  out.writeln("loading =", flat(q));
  out.writeln("log-log slope between the first two =", std::log(flat(q)[1] / flat(q)[0]) / std::log(4.0));
}
```

Output

```text
loading = [3.0000, 6.0000, 12.0000]
log-log slope between the first two = 0.5000
```
<!-- /example -->

### Example 2

With n = 1 the loading is linear in the pressure, {math}`q = KP`.

<!-- example: natsci/reference/surface/freundlich_2.cpp -->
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
  const auto p = pluss::series::make({0.5, 1.0, 2.0});
  out.writeln("loading =", flat(chemistry::surface::freundlich(p, 3.0, 1.0)), " K P =", flat(p.mul(3.0)));
}
```

Output

```text
loading = [1.5000, 3.0000, 6.0000]  K P = [1.5000, 3.0000, 6.0000]
```
<!-- /example -->

### Example 3

Several exponents at once, with a `Series` for n: the loading at P = 8 for n = 1, 2, 3 is 8, 8^(1/2) and 8^(1/3).

<!-- example: natsci/reference/surface/freundlich_3.cpp -->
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
  const auto p = pluss::series::full({3}, 8.0, f64);
  const auto n = pluss::series::make({1.0, 2.0, 3.0});
  out.writeln("loading =", flat(chemistry::surface::freundlich(p, 1.0, n)));
  out.writeln("exact   =", std::pow(8.0, 1.0), std::pow(8.0, 0.5), std::pow(8.0, 1.0 / 3.0));
}
```

Output

```text
loading = [8.00000, 2.82843, 2.00000]
exact   = 8.00000 2.82843 2.00000
```
<!-- /example -->

## See Also

- [`surface::sips`](sips.md) is the saturating form.
- [`surface::langmuir`](langmuir.md) for ideal sites.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="langmuir_competitive.html">
    <span class="label">Previous</span>
    <span class="title">langmuir_competitive</span>
  </a>
  <a class="next-link" href="sips.html">
    <span class="label">Next</span>
    <span class="title">sips</span>
  </a>
</div>
<!-- apiref:nav:end -->
