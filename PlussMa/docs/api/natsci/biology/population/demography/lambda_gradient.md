# `demo::lambda_gradient`

[Back to Demography](../demography.md)

The derivative of the growth rate with respect to the parameters that build a matrix.

## Signature

```cpp
pluss::Series demography::lambda_gradient(
    const std::function<pluss::Series(const pluss::Series&)>& matrix_fn,
    const pluss::Series& theta,
    double relative_step = 1e-6);
```

## What It Does

Vital rates are usually functions of lower-level parameters `theta` (a survival probability, a growth coefficient). The chain rule gives

```{math}
\frac{\partial \lambda}{\partial \theta_p} = \sum_{ij} s_{ij}\, \frac{\partial a_{ij}}{\partial \theta_p},
```

where `s` is the sensitivity of `lambda` to each entry. The derivatives of the entries are taken by differences, scaled to each parameter, and the sensitivities are exact. Call it to rank parameters by their effect on population growth.

## Parameters

`matrix_fn`
: Callable mapping `theta` `[..., P]` to the matrix `[..., k, k]`.

`theta`
: Parameter values, `[..., P]`.

`relative_step`
: Step of the difference relative to the size of each parameter. The default suits smooth functions; raise it if the matrix is computed with limited precision.

## Returns

A `Series` of shape `[..., P]`: `d lambda / d theta_p`.

## Errors

None are raised.

## Practical Examples

### Example 1

A two-stage matrix `[[0, f], [s, g]]` with parameters `(s, f)`: the gradient equals the closed form `d lambda / d s = f / sqrt(g^2 + 4 s f)`.

<!-- example: natsci/reference/demography/lambda_gradient_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double g = 0.5;
  const auto matrix_fn = [&](const pluss::Series &theta) {
    const auto s = theta.slice(-1, 0, 1, 1), f = theta.slice(-1, 1, 2, 1);
    const auto z = s.mul(0.0);
    return pluss::series::pile({pluss::series::unite({z, f}, -1), pluss::series::unite({s, z.add(g)}, -1)}, -2);
  };
  const auto grad = demo::lambda_gradient(matrix_fn, pluss::make_series({0.4, 1.2}));
  const double root = std::sqrt(g * g + 4.0 * 0.4 * 1.2);
  out.writeln("gradient =", grad.items<double>());
  out.writeln("exact    =", std::vector<double>{1.2 / root, 0.4 / root});
}
```

Output

```text
gradient = [0.81461308, 0.27153769]
exact    = [0.81461308, 0.27153769]
```
<!-- /example -->

### Example 2

Which parameter matters: survival against fertility for the three-stage population.

<!-- example: natsci/reference/demography/lambda_gradient_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto matrix_fn = [](const pluss::Series &theta) {
    const auto s = theta.slice(-1, 0, 1, 1), f = theta.slice(-1, 1, 2, 1);
    const auto z = s.mul(0.0);
    return pluss::series::pile({pluss::series::unite({z, f, f.mul(2.0)}, -1), pluss::series::unite({s, z.add(0.3), z}, -1), pluss::series::unite({z, s.mul(0.5), z.add(0.8)}, -1)}, -2);
  };
  const auto grad = demo::lambda_gradient(matrix_fn, pluss::make_series({0.4, 1.5}));
  out.writeln("d lambda / d (survival, fertility) =", grad.items<double>());
}
```

Output

```text
d lambda / d (survival, fertility) = [1.238974, 0.223308]
```
<!-- /example -->

### Example 3

The step: the same gradient with the default relative step and with a larger one of `1e-4`; the entries here are linear in the parameters, so both difference quotients are exact and the two results agree; a curved dependence would show a difference of the order of the step squared.

<!-- example: natsci/reference/demography/lambda_gradient_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto matrix_fn = [](const pluss::Series &theta) {
    const auto s = theta.slice(-1, 0, 1, 1), f = theta.slice(-1, 1, 2, 1);
    const auto z = s.mul(0.0);
    return pluss::series::pile({pluss::series::unite({z, f}, -1), pluss::series::unite({s, z.add(0.5)}, -1)}, -2);
  };
  const auto theta = pluss::make_series({0.4, 1.2});
  out.writeln("default step 1e-6 =", demo::lambda_gradient(matrix_fn, theta).items<double>());
  out.writeln("step 1e-4         =", demo::lambda_gradient(matrix_fn, theta, 1e-4).items<double>());
}
```

Output

```text
default step 1e-6 = [0.81461308, 0.27153769]
step 1e-4         = [0.81461308, 0.27153769]
```
<!-- /example -->

## See Also

- [`structured::sensitivity`](../structured/sensitivity.md) is the derivative with respect to matrix entries.
- [`demography::ltre_fixed`](ltre_fixed.md) explains a difference in `lambda`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="amplification.html">
    <span class="label">Previous</span>
    <span class="title">amplification</span>
  </a>
</div>
<!-- apiref:nav:end -->
