# `ctl::elasticities`

[Back to Metabolic control analysis](../control.md)

The elasticities of the reaction rates to the metabolite concentrations.

## Signature

```cpp
pluss::Series ctl::elasticities(
    const ctl::RateFn& v,
    const pluss::Series& x,
    double rel = 1e-6,
    double floor = 1e-12);
```

## What It Does

The elasticity matrix `E = dv / dx` says how each reaction rate responds to each concentration, with all other concentrations held fixed. It is the local, single-reaction input of metabolic control analysis. The derivative is a central difference with step `rel * max(|x|, floor)`; for a rate law whose derivatives are known in closed form, pass those to [`ctl::coefficients`](coefficients.md) directly. `ctl::RateFn` is a function from concentrations `[..., S]` to rates `[..., R]`, so every lane of `x` is evaluated at once.

## Parameters

`v`
: The rate law, concentrations `[..., S]` to rates `[..., R]`.

`x`
: The concentrations at which to differentiate, `[..., S]`.

`rel`
: The relative step of the central difference. Smaller is more accurate until rounding dominates.

`floor`
: The smallest concentration used to size the step, so a concentration of zero still gets a step.

## Returns

A `Series` `[..., R, S]` with entry `(r, s) = d v_r / d x_s`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `rel` is not positive.

## Practical Examples

### Example 1

A linear pathway with mass-action rates: the elasticities are the constants of the rates, `-0.5` and `0` for R1, `2` and `-1` for R2, `0` and `1.5` for R3.

<!-- example: natsci/reference/control/elasticities_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto e = ctl::elasticities(rates, pluss::make_series({1.2, 0.9}));
  for (int r = 0; r < 3; ++r)
    out.writeln("reaction", r + 1, e.select(0, r).items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("largest difference from the constants =", e.sub(elasticity).abs().amax().item<double>());
}
```

Output

```text
reaction 1 [-0.500000, 0.000000]
reaction 2 [2.000000, -1.000000]
reaction 3 [0.000000, 1.500000]
largest difference from the constants = 1.1e-10
```
<!-- /example -->

### Example 2

The step size trades truncation against rounding: errors of the elasticity of a saturable rate `10 s / (2 + s)` at `s = 1`, whose exact value is `10 * 2 / 3^2 = 2.2222`, for three relative steps.

<!-- example: natsci/reference/control/elasticities_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const ctl::RateFn mm = [](const pluss::Series &x) { return x.mul(10.0).div(x.add(2.0)); };
  const auto x = pluss::make_series({1.0}).unsqueeze(-1);
  for (double rel : {1e-2, 1e-4, 1e-6})
    out.writeln("rel =", rel, " error =", ctl::elasticities(mm, x, rel).sub(20.0 / 9.0).abs().reshape({1}).items<double>()[0]);
}
```

Output

```text
rel = 1.00e-02  error = 2.47e-05
rel = 1.00e-04  error = 2.47e-09
rel = 1.00e-06  error = 2.07e-10
```
<!-- /example -->

### Example 3

Lanes: the same saturable rate at four concentrations in one call, against the closed form `Vmax Km / (Km + s)^2`.

<!-- example: natsci/reference/control/elasticities_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const ctl::RateFn mm = [](const pluss::Series &x) { return x.mul(10.0).div(x.add(2.0)); };
  const auto s = pluss::make_series({0.5, 1.0, 2.0, 5.0});
  out.writeln("shape =", ctl::elasticities(mm, s.unsqueeze(-1)).sizes());
  out.writeln("elasticity =", ctl::elasticities(mm, s.unsqueeze(-1)).reshape({4}).items<double>());
  out.writeln("closed     =", s.add(2.0).square().reciprocal().mul(20.0).items<double>());
}
```

Output

```text
shape = [4, 1, 1]
elasticity = [3.20000, 2.22222, 1.25000, 0.40816]
closed     = [3.20000, 2.22222, 1.25000, 0.40816]
```
<!-- /example -->

### Example 4

A non-positive step is rejected.

<!-- example: natsci/reference/control/elasticities_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const ctl::RateFn mm = [](const pluss::Series &x) { return x.mul(10.0).div(x.add(2.0)); };
  try {
    ctl::elasticities(mm, pluss::make_series({1.0}), 0.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: control::elasticities: relative step must be positive
```
<!-- /example -->

## See Also

- [`ctl::coefficients`](coefficients.md) takes the elasticities.
- [`ctl::response`](response.md) uses the derivatives with respect to parameters.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="conservation_laws.html">
    <span class="label">Next</span>
    <span class="title">conservation_laws</span>
  </a>
</div>
<!-- apiref:nav:end -->
