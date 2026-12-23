# `surface::temkin`

[Back to Adsorption and surface reactions](../surface.md)

Temkin coverage with a heat of adsorption that falls linearly.

## Signature

```cpp
pluss::Series surface::temkin(
    const pluss::Series& pressure,
    const dynamics::Coeff& a,
    const dynamics::Coeff& b,
    const dynamics::Coeff& temperature);
```

## What It Does

The coverage {math}`\theta = (RT/b)\ln(AP)` of a surface whose heat of adsorption falls linearly with the coverage, valid for middle coverages: it is zero at {math}`P = 1/A`, increases by {math}`(RT/b)\ln 10` for each tenfold rise in the pressure, and is not limited above (use it only between about 0.2 and 0.8). A higher {math}`b` gives a slower rise.

## Parameters

`pressure`
: The pressures, a `Series` of any shape, positive.

`a`
: The binding constant at zero coverage, the inverse of the pressure unit: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`b`
: The rate at which the heat of adsorption falls with the coverage, in J/mol: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`temperature`
: The temperature, in K: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

## Returns

The coverage as a `Series` of the shape of `pressure`.

## Errors

Raises no error of its own. A pressure that is not positive gives a value that is not a number or infinite.

## Practical Examples

### Example 1

The coverage rises by {math}`(RT/b)\ln 10` for each decade of pressure; the difference of two coverages a decade apart is compared with it.

<!-- example: natsci/reference/surface/temkin_1.cpp -->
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
  const auto p = pluss::series::make({1e2, 1e3, 1e4});
  const auto theta = chemistry::surface::temkin(p, 1e-3, 8000.0, 300.0);
  out.writeln("coverage =", flat(theta));
  out.writeln("difference per decade =", flat(theta)[1] - flat(theta)[0], flat(theta)[2] - flat(theta)[1], " (R T / b) ln 10 =", gas_constant * 300.0 / 8000.0 * std::log(10.0));
}
```

Output

```text
coverage = [-0.7179, 0.0000, 0.7179]
difference per decade = 0.7179 0.7179  (R T / b) ln 10 = 0.7179
```
<!-- /example -->

### Example 2

Zero coverage at the pressure 1/A.

<!-- example: natsci/reference/surface/temkin_2.cpp -->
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
  const auto p = pluss::series::make({1000.0});
  out.writeln("coverage at P = 1/A =", flat(chemistry::surface::temkin(p, 1e-3, 8000.0, 300.0)));
}
```

Output

```text
coverage at P = 1/A = [0.000000]
```
<!-- /example -->

### Example 3

Temperatures as a `Series`: the coverage at the same pressure rises with the temperature in this form (the validity range moves with it).

<!-- example: natsci/reference/surface/temkin_3.cpp -->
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
  const auto p = pluss::series::full({3}, 1e4, f64);
  const auto t = pluss::series::make({250.0, 300.0, 350.0});
  out.writeln("coverage =", flat(chemistry::surface::temkin(p, 1e-3, 8000.0, t)));
}
```

Output

```text
coverage = [0.5983, 0.7179, 0.8376]
```
<!-- /example -->

## See Also

- [`surface::langmuir`](langmuir.md) for sites of equal strength.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sips.html">
    <span class="label">Previous</span>
    <span class="title">sips</span>
  </a>
  <a class="next-link" href="bet.html">
    <span class="label">Next</span>
    <span class="title">bet</span>
  </a>
</div>
<!-- apiref:nav:end -->
