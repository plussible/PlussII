# `ipm::net_reproductive_rate`

[Back to Integral projection models](../ipm.md)

The expected number of offspring per individual over its life.

## Signature

```cpp
pluss::Series ipm::net_reproductive_rate(
    const pluss::Series& survival_growth,
    const pluss::Series& fecundity);
```

## What It Does

`R0` is the dominant eigenvalue of `A_F (I - A_P)^-1`: the matrix that takes a cohort of newborns to the cohort of their offspring over a lifetime. It is the generation-to-generation growth, and `R0 > 1` exactly when the growth rate `lambda > 1`. With constant survival `s` and fecundity `f`, it is `f / (1 - s)`.

## Parameters

`survival_growth`
: The matrix `A_P` of survival and growth, `[..., n, n]`.

`fecundity`
: The matrix `A_F` of reproduction, `[..., n, n]`, for example the discretised `f(z) D(z')`.

## Returns

A `Series` `[...]` of `R0` values.

## Errors

A singular `I - A_P` is reported by the solver as a `pluss::Error`.

## Practical Examples

### Example 1

Survival 0.8 with Gaussian growth and constant fecundity 0.5 into a Gaussian offspring size: `R0 = 0.5 / (1 - 0.8) = 2.5`.

<!-- example: natsci/reference/ipm/net_reproductive_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 400);
  const auto growth = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(0.8);
  };
  const auto offspring = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.0).add(1.0), pluss::make_series({1.0})).mul(0.5);
  };
  const auto p = ipm::discretize(growth, mesh), f = ipm::discretize(offspring, mesh);
  out.writeln("R0 =", ipm::net_reproductive_rate(p, f).item<double>(), " exact 2.5");
}
```

Output

```text
R0 = 2.500000  exact 2.5
```
<!-- /example -->

### Example 2

`R0` and `lambda` lie on the same side of 1: the sum kernel `P + F` has growth rate `lambda`.

<!-- example: natsci/reference/ipm/net_reproductive_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 300);
  const auto growth = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(0.8);
  };
  for (double fecundity : {0.1, 0.2, 0.5}) {
    const auto offspring = [&](const pluss::Series &zprime, const pluss::Series &z) {
      return ipm::gaussian_density(zprime, z.mul(0.0).add(1.0), pluss::make_series({1.0})).mul(fecundity);
    };
    const auto p = ipm::discretize(growth, mesh), f = ipm::discretize(offspring, mesh);
    out.writeln("fecundity =", fecundity, " R0 =", ipm::net_reproductive_rate(p, f).item<double>(), " lambda =", ipm::analyze(p.add(f), mesh.h).lambda.item<double>());
  }
}
```

Output

```text
fecundity = 0.100000  R0 = 0.500000  lambda = 0.900000
fecundity = 0.200000  R0 = 1.000000  lambda = 1.000000
fecundity = 0.500000  R0 = 2.500000  lambda = 1.300000
```
<!-- /example -->

### Example 3

A batch: three fecundities at once.

<!-- example: natsci/reference/ipm/net_reproductive_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 200);
  const auto fecundity = pluss::make_series({0.1, 0.2, 0.5}).reshape({3, 1, 1});
  const auto growth = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(0.8);
  };
  const auto offspring = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.0).add(1.0), pluss::make_series({1.0})).mul(fecundity);
  };
  out.writeln("R0 =", ipm::net_reproductive_rate(ipm::discretize(growth, mesh), ipm::discretize(offspring, mesh)).items<double>());
}
```

Output

```text
R0 = [0.500000, 1.000000, 2.500000]
```
<!-- /example -->

## See Also

- [`ipm::life_expectancy`](life_expectancy.md) gives the lifetime part.
- [`ipm::analyze`](analyze.md) gives the growth rate that `R0` agrees with about 1.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="life_expectancy.html">
    <span class="label">Previous</span>
    <span class="title">life_expectancy</span>
  </a>
  <a class="next-link" href="spreading_speed.html">
    <span class="label">Next</span>
    <span class="title">spreading_speed</span>
  </a>
</div>
<!-- apiref:nav:end -->
