# `ipm::life_expectancy`

[Back to Integral projection models](../ipm.md)

The expected number of steps an individual of each size stays in the state space.

## Signature

```cpp
pluss::Series ipm::life_expectancy(
    const pluss::Series& survival_growth);
```

## What It Does

Given the matrix `A_P` of survival and growth (without reproduction), the expected time before leaving the state space, starting from size `z_j`, is the column sum of the fundamental matrix `(I - A_P)^-1`. With constant survival `s` and a mesh large enough that growth stays inside it, it is `1 / (1 - s)`; mass leaving the mesh makes it smaller.

## Parameters

`survival_growth`
: The discretised survival and growth kernel `[..., n, n]`. Its dominant eigenvalue must be below 1, or the inverse does not exist as a positive matrix.

## Returns

A `Series` `[..., n]`: the expected time for each starting size.

## Errors

A singular `I - A_P` is reported by the solver as a `pluss::Error`.

## Practical Examples

### Example 1

Survival 0.8 with Gaussian growth: the expected lifetime is `1 / (1 - 0.8) = 5` away from the edges of the mesh.

<!-- example: natsci/reference/ipm/life_expectancy_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(0.8);
  };
  const auto eta = ipm::life_expectancy(ipm::discretize(kernel, mesh));
  out.writeln("at the middle of the mesh =", eta.slice(0, 198, 202, 1).items<double>());
  out.writeln("exact 1 / (1 - s) =", 1.0 / (1.0 - 0.8));
  out.writeln("at the lower edge =", eta.select(0, 0).item<double>());
}
```

Output

```text
at the middle of the mesh = [5.000000, 5.000000, 5.000000, 5.000000]
exact 1 / (1 - s) = 5.000000
at the lower edge = 4.999879
```
<!-- /example -->

### Example 2

Size-dependent survival: larger individuals survive better, and the expected lifetime rises with size.

<!-- example: natsci/reference/ipm/life_expectancy_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mesh = ipm::mesh(0.0, 10.0, 200);
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    const auto survival = z.sub(5.0).mul(0.6).sigmoid().mul(0.95);
    return ipm::gaussian_density(zprime, z.mul(0.9).add(0.8), pluss::make_series({0.5})).mul(survival);
  };
  const auto eta = ipm::life_expectancy(ipm::discretize(kernel, mesh));
  out.writeln("sizes     =", mesh.nodes.slice(0, 9, 200, 40).items<double>());
  out.writeln("lifetimes =", eta.slice(0, 9, 200, 40).items<double>());
}
```

Output

```text
sizes     = [0.4750, 2.4750, 4.4750, 6.4750, 8.4750]
lifetimes = [1.0650, 1.2304, 1.8250, 3.4332, 5.5441]
```
<!-- /example -->

### Example 3

Two survival levels at once: a batch of kernels gives a batch of lifetimes.

<!-- example: natsci/reference/ipm/life_expectancy_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mesh = ipm::mesh(-6.0, 10.0, 200);
  const auto survival = pluss::make_series({0.5, 0.8}).reshape({2, 1, 1});
  const auto kernel = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(survival);
  };
  const auto eta = ipm::life_expectancy(ipm::discretize(kernel, mesh));
  out.writeln("shape =", eta.sizes());
  out.writeln("at the middle: ", eta.select(1, 100).items<double>(), " exact 2, 5");
}
```

Output

```text
shape = [2, 200]
at the middle:  [2.0000, 5.0000]  exact 2, 5
```
<!-- /example -->

## See Also

- [`ipm::net_reproductive_rate`](net_reproductive_rate.md) uses the same fundamental matrix.
- [`ipm::discretize`](discretize.md) builds the argument.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="analyze.html">
    <span class="label">Previous</span>
    <span class="title">analyze</span>
  </a>
  <a class="next-link" href="net_reproductive_rate.html">
    <span class="label">Next</span>
    <span class="title">net_reproductive_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
