# `ipm::discretize`

[Back to Integral projection models](../ipm.md)

The matrix `A_ij = h K(z_i, z_j)` of a kernel on a mesh.

## Signature

```cpp
pluss::Series ipm::discretize(
    const ipm::Kernel& k,
    const ipm::Mesh& m);
```

## What It Does

Evaluates the kernel `K(z', z)` at every pair of nodes and multiplies by the cell width, so that the matrix acts on the vector of densities as the integral operator does. The kernel is called once with `z'` shaped `[n, 1]` and `z` shaped `[1, n]`, and returns `[n, n]`, or `[..., n, n]` when its parameters carry leading axes: that is how a batch of kernels is discretised at once. `ipm::gaussian_density(x, mean, sd)` is the usual building block for growth kernels.

## Parameters

`k`
: The kernel `(z_prime, z) -> Series`, `K(z', z)` the density of offspring or survivors of size `z'` per individual of size `z`. It must broadcast `[n, 1]` against `[1, n]`.

`m`
: The mesh from [`ipm::mesh`](mesh.md).

## Returns

A `Series` `[..., n, n]` whose entry `(i, j)` is `h K(z_i, z_j)`.

## Errors

None are raised.

## Practical Examples

### Example 1

A Gaussian growth kernel with survival 1.3: each column integrates to 1.3, up to the mass that leaves the mesh.

<!-- example: natsci/reference/ipm/discretize_1.cpp -->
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
  out.writeln("shape =", a.sizes());
  out.writeln("column sums at the centre of the mesh =", a.sum(-2, false).slice(0, 195, 200, 1).items<double>());
}
```

Output

```text
shape = [400, 400]
column sums at the centre of the mesh = [1.300000, 1.300000, 1.300000, 1.300000, 1.300000]
```
<!-- /example -->

### Example 2

Three kernels at once: parameters with leading axes give a batch of matrices.

<!-- example: natsci/reference/ipm/discretize_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 200);
  const auto slope = pluss::make_series({0.3, 0.5, 0.7}).reshape({3, 1, 1});
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(slope).add(1.0), pluss::make_series({1.0}));
  };
  const auto a = ipm::discretize(kernel, mesh);
  out.writeln("shape =", a.sizes());
  out.writeln("mass at the middle node, per kernel =", a.select(2, 100).sum(-1, false).items<double>());
}
```

Output

```text
shape = [3, 200, 200]
mass at the middle node, per kernel = [1.000000, 1.000000, 1.000000]
```
<!-- /example -->

### Example 3

The discretised matrix applied to a density is the integral of the kernel against it: a density at 2 is carried to the kernel's own density at `1 + 0.5 * 2 = 2`.

<!-- example: natsci/reference/ipm/discretize_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // growth kernel: constant survival c, next size ~ Normal(1 + 0.5 z, 1)
  const double c = 1.3;
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(c);
  };
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto a = ipm::discretize(kernel, mesh);
  const auto n0 = ipm::gaussian_density(mesh.nodes, pluss::make_series({2.0}), pluss::make_series({0.05}));
  const auto n1 = a.matmul(n0.unsqueeze(-1)).squeeze(-1);
  const auto exact = ipm::gaussian_density(mesh.nodes, pluss::make_series({2.0}), pluss::make_series({std::sqrt(1.0 + 0.25 * 0.0025)})).mul(c);
  out.writeln("largest difference from the exact image =", n1.sub(exact).abs().amax().item<double>());
}
```

Output

```text
largest difference from the exact image = 4.47e-14
```
<!-- /example -->

## See Also

- [`ipm::analyze`](analyze.md) takes the matrix.
- [`ipm::life_expectancy`](life_expectancy.md) takes the survival-growth part.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mesh.html">
    <span class="label">Previous</span>
    <span class="title">mesh</span>
  </a>
  <a class="next-link" href="analyze.html">
    <span class="label">Next</span>
    <span class="title">analyze</span>
  </a>
</div>
<!-- apiref:nav:end -->
