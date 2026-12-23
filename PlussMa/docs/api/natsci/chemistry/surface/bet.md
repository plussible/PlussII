# `surface::bet`

[Back to Adsorption and surface reactions](../surface.md)

Brunauer-Emmett-Teller multilayer loading.

## Signature

```cpp
pluss::Series surface::bet(
    const pluss::Series& x,
    const dynamics::Coeff& c,
    double layers = 0.0);
```

## What It Does

The loading in units of the monolayer, {math}`q/q_m`, at the relative pressure {math}`x = P/P_{sat}`, with the constant {math}`c` that measures how much more strongly the first layer is held than the later ones. For `layers` of zero the number of layers is unlimited, {math}`q/q_m = cx/((1-x)(1-x+cx))`, which grows without limit as {math}`x \to 1`. For a positive number of layers {math}`n` the finite sum {math}`cx[1-(n+1)x^n+nx^{n+1}]/((1-x)[1+(c-1)x-cx^{n+1}])` applies, which stays finite at {math}`x = 1`. With one layer it is the Langmuir isotherm with {math}`K = c/P_{sat}`.

## Parameters

`x`
: The relative pressures, a `Series` of any shape, between 0 and 1.

`c`
: The BET constant, greater than one for a type II isotherm: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`layers`
: The number of layers allowed, or zero (the default) for any number. A value of 1 gives the Langmuir form.

## Returns

The relative loading {math}`q/q_m` as a `Series` of the shape of `x`.

## Errors

Raises no error of its own. At {math}`x = 1` the form for any number of layers is not finite.

## Practical Examples

### Example 1

Unlimited layers with c = 50 at five relative pressures: the loading is the formula {math}`cx/((1-x)(1-x+cx))`, and it is close to the monolayer (0.94) at x = 0.1.

<!-- example: natsci/reference/surface/bet_1.cpp -->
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
  const auto x = pluss::series::make({0.05, 0.1, 0.2, 0.3, 0.5});
  const auto q = chemistry::surface::bet(x, 50.0);
  const auto formula = x.mul(50.0).div(x.neg().add(1.0)).div(x.neg().add(1.0).add(x.mul(50.0)));
  out.writeln("q / q_m =", flat(q));
  out.writeln("formula =", flat(formula));
}
```

Output

```text
q / q_m = [0.7628, 0.9416, 1.1574, 1.3649, 1.9608]
formula = [0.7628, 0.9416, 1.1574, 1.3649, 1.9608]
```
<!-- /example -->

### Example 2

A finite number of layers against the direct sum of the BET model, {math}`q/q_m = cx\sum_{i=1}^n ix^{i-1}/(1 + c\sum_{i=1}^n x^i)`, for n = 3 layers: the two agree to rounding.

<!-- example: natsci/reference/surface/bet_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto x = pluss::series::make({0.1, 0.3, 0.6, 0.9});
  const double c = 50.0;
  auto numerator = pluss::series::zeros_like(x), denominator = pluss::series::zeros_like(x);
  for (int i = 1; i <= 3; ++i) {
    numerator = numerator.add(x.pow(static_cast<double>(i - 1)).mul(static_cast<double>(i)));
    denominator = denominator.add(x.pow(static_cast<double>(i)));
  }
  const auto sum = x.mul(c).mul(numerator).div(denominator.mul(c).add(1.0));
  const auto q = chemistry::surface::bet(x, c, 3.0);
  out.writeln("closed form =", flat(q));
  out.writeln("direct sum  =", flat(sum));
  out.writeln("largest difference =", flat(q.sub(sum).abs().amax())[0]);
}
```

Output

```text
closed form = [9.389e-01, 1.284e+00, 1.645e+00, 1.914e+00]
direct sum  = [9.389e-01, 1.284e+00, 1.645e+00, 1.914e+00]
largest difference = 1.554e-15
```
<!-- /example -->

### Example 3

One layer is the Langmuir isotherm, and many layers approach the unlimited form.

<!-- example: natsci/reference/surface/bet_3.cpp -->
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
  const auto x = pluss::series::make({0.1, 0.3, 0.6});
  out.writeln("one layer =", flat(chemistry::surface::bet(x, 20.0, 1.0)));
  out.writeln("Langmuir  =", flat(x.mul(20.0).div(x.mul(20.0).add(1.0))));
  out.writeln("40 layers =", flat(chemistry::surface::bet(x, 20.0, 40.0)));
  out.writeln("unlimited =", flat(chemistry::surface::bet(x, 20.0)));
}
```

Output

```text
one layer = [0.66667, 0.85714, 0.92308]
Langmuir  = [0.66667, 0.85714, 0.92308]
40 layers = [0.76628, 1.27932, 2.41935]
unlimited = [0.76628, 1.27932, 2.41935]
```
<!-- /example -->

### Example 4

A `Series` for c gives one isotherm per constant: a larger c fills the monolayer at a lower pressure.

<!-- example: natsci/reference/surface/bet_4.cpp -->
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
  const auto x = pluss::series::full({3}, 0.1, f64);
  const auto c = pluss::series::make({5.0, 50.0, 500.0});
  out.writeln("q / q_m at x = 0.1 for c = 5, 50, 500 =", flat(chemistry::surface::bet(x, c)));
}
```

Output

```text
q / q_m at x = 0.1 for c = 5, 50, 500 = [0.3968, 0.9416, 1.0915]
```
<!-- /example -->

## See Also

- [`surface::bet_fit`](bet_fit.md) recovers the monolayer loading and the constant from measured loadings.
- [`surface::specific_surface_area`](specific_surface_area.md) turns the monolayer loading into an area.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="temkin.html">
    <span class="label">Previous</span>
    <span class="title">temkin</span>
  </a>
  <a class="next-link" href="bet_fit.html">
    <span class="label">Next</span>
    <span class="title">bet_fit</span>
  </a>
</div>
<!-- apiref:nav:end -->
