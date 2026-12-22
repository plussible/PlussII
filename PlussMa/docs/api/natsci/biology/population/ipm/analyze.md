# `ipm::analyze`

[Back to Integral projection models](../ipm.md)

The growth rate, stable size density, reproductive value, sensitivity and elasticity of a discretised model.

## Signature

```cpp
ipm::Analysis ipm::analyze(
    const pluss::Series& a,
    double h);
```

## What It Does

Finds the dominant eigenvalue of the matrix and its right and left eigenvectors, and scales them to the continuous normalisations: the stable density `w(z)` integrates to 1 and the reproductive value `v(z)` satisfies `integral v w dz = 1`. The sensitivity kernel `s(z', z) = v(z') w(z)` gives the change of the growth rate per change of the kernel, and the elasticity kernel `e = K s / lambda` integrates to 1. For a Gaussian growth kernel with constant survival `c` the answer is known in closed form: `lambda = c`, `v = 1`, and `w` is the stationary density of the growth process.

## Parameters

`a`
: The discretised matrix `[..., n, n]` from [`ipm::discretize`](discretize.md), nonnegative.

`h`
: The cell width of the mesh. It sets the scale of the normalisations.

## Returns

`ipm::Analysis` with fields:

| Field | Type | Meaning |
|---|---|---|
| `lambda` | `Series` `[...]` | The dominant eigenvalue: the asymptotic growth rate per step. |
| `w` | `Series` `[..., n]` | The stable size density, `h sum w = 1`. |
| `v` | `Series` `[..., n]` | The reproductive value, `h sum v w = 1`. |
| `sensitivity` | `Series` `[..., n, n]` | `v(z') w(z)`. |
| `elasticity` | `Series` `[..., n, n]` | `K(z', z) s(z', z) / lambda`, summing to 1 when weighted by `h^2`. |
| `converged` | `bool` | True when the eigenvalue solver converged. |

## Errors

None are raised; check `converged`.

## Practical Examples

### Example 1

The closed form: growth rate `c = 1.3`, reproductive value 1, and the stationary density `Normal(2, 1/(1 - 0.25))` of the growth process.

<!-- example: natsci/reference/ipm/analyze_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // growth kernel: constant survival c, next size ~ Normal(1 + 0.5 z, 1)
  const double c = 1.3;
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(c);
  };
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto an = ipm::analyze(ipm::discretize(kernel, mesh), mesh.h);
  out.writeln("lambda =", an.lambda.item<double>(), " exact", c);
  out.writeln("v at the middle node =", an.v.select(0, 200).item<double>(), " exact 1");
  const auto stationary = ipm::gaussian_density(mesh.nodes, pluss::make_series({2.0}), pluss::make_series({std::sqrt(1.0 / 0.75)}));
  out.writeln("largest difference of w from the stationary density =", an.w.sub(stationary).abs().amax().item<double>());
  out.writeln("converged =", an.converged);
}
```

Output

```text
lambda = 1.300000  exact 1.300000
v at the middle node = 1.000000  exact 1
largest difference of w from the stationary density = 0.000000
converged = true
```
<!-- /example -->

### Example 2

The normalisations and the elasticity: `w` integrates to 1, `v w` integrates to 1, and the elasticities sum to 1.

<!-- example: natsci/reference/ipm/analyze_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // growth kernel: constant survival c, next size ~ Normal(1 + 0.5 z, 1)
  const double c = 1.3;
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(c);
  };
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto a = ipm::discretize(kernel, mesh);
  const auto an = ipm::analyze(a, mesh.h);
  out.writeln("h sum w       =", an.w.sum().item<double>() * mesh.h);
  out.writeln("h sum v w     =", an.v.mul(an.w).sum().item<double>() * mesh.h);
  out.writeln("sum elasticity * h^2 =", an.elasticity.sum().item<double>() * mesh.h * mesh.h);
  out.writeln("shapes =", an.sensitivity.sizes(), an.elasticity.sizes());
}
```

Output

```text
h sum w       = 1.000000
h sum v w     = 1.000000
sum elasticity * h^2 = 1.000000
shapes = [400, 400] [400, 400]
```
<!-- /example -->

### Example 3

Three kernels at once: the growth rate follows each kernel's survival, here `c = 0.9, 1.0, 1.3`.

<!-- example: natsci/reference/ipm/analyze_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 300);
  const auto survival = pluss::make_series({0.9, 1.0, 1.3}).reshape({3, 1, 1});
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(survival);
  };
  const auto an = ipm::analyze(ipm::discretize(kernel, mesh), mesh.h);
  out.writeln("lambda =", an.lambda.items<double>());
  out.writeln("shape of w =", an.w.sizes());
}
```

Output

```text
lambda = [0.900000, 1.000000, 1.300000]
shape of w = [3, 300]
```
<!-- /example -->

## See Also

- [`ipm::discretize`](discretize.md) builds the matrix.
- [`ipm::life_expectancy`](life_expectancy.md) and [`ipm::net_reproductive_rate`](net_reproductive_rate.md) analyse the parts separately.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="discretize.html">
    <span class="label">Previous</span>
    <span class="title">discretize</span>
  </a>
  <a class="next-link" href="life_expectancy.html">
    <span class="label">Next</span>
    <span class="title">life_expectancy</span>
  </a>
</div>
<!-- apiref:nav:end -->
