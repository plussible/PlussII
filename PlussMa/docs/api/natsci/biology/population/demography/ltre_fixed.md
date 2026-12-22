# `demo::ltre_fixed`

[Back to Demography](../demography.md)

Decompose the difference in growth rate between two environments into the contribution of each matrix entry.

## Signature

```cpp
pluss::Series demography::ltre_fixed(
    const pluss::Series& treatment,
    const pluss::Series& reference);
```

## What It Does

A fixed-design life table response experiment asks which vital rates explain why two populations grow at different rates. The contribution of entry `(i, j)` is the change in the entry times the sensitivity of `lambda` evaluated at the midpoint matrix:

```{math}
C_{ij} = \left(a_{ij}^{\mathrm{trt}} - a_{ij}^{\mathrm{ref}}\right) s_{ij}\!\left(\tfrac{A^{\mathrm{trt}} + A^{\mathrm{ref}}}{2}\right).
```

The contributions add up to approximately `lambda_trt - lambda_ref`; the approximation is exact to second order in the difference. A large entry points at the vital rate that drives the difference.

## Parameters

`treatment`
: The matrix of the population of interest, `[..., k, k]`.

`reference`
: The reference matrix, same shape.

## Returns

A `Series` shaped like the matrices.

## Errors

Raises `pluss::Error` when a matrix is not square or has a negative entry.

## Practical Examples

### Example 1

The contributions of the three-stage population compared with a degraded one: their sum matches the difference in growth rates.

<!-- example: natsci/reference/demography/ltre_fixed_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto worse = pluss::make_series({0.0, 1.2, 2.4,  0.3, 0.3, 0.0,  0.0, 0.5, 0.7}).reshape({3, 3});
  const auto c = demo::ltre_fixed(a, worse);
  out.writeln("sum of contributions =", c.sum().item<double>());
  out.writeln("lambda difference    =", st::dominant(a).lambda.sub(st::dominant(worse).lambda).item<double>());
}
```

Output

```text
sum of contributions = 0.214356
lambda difference    = 0.214486
```
<!-- /example -->

### Example 2

Which entry matters: only survival differs, so only its contribution is nonzero.

<!-- example: natsci/reference/demography/ltre_fixed_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto lower = pluss::make_series({0.0, 1.5, 3.0,  0.2, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto c = demo::ltre_fixed(a, lower);
  for (int i = 0; i < 3; ++i)
    out.writeln(c.select(0, i).items<double>());
}
```

Output

```text
[0.000000, 0.000000, 0.000000]
[0.219250, 0.000000, 0.000000]
[0.000000, 0.000000, 0.000000]
```
<!-- /example -->

### Example 3

Lanes: three treatments against one reference, broadcast along the leading axis.

<!-- example: natsci/reference/demography/ltre_fixed_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto scale = pluss::make_series({0.8, 1.0, 1.2}).reshape({3, 1, 1});
  const auto treatments = a.mul(scale);
  const auto c = demo::ltre_fixed(treatments, a.unsqueeze(0).expand({3, 3, 3}).contiguous());
  out.writeln("shape =", c.sizes());
  out.writeln("sum per lane =", c.sum(-1, false).sum(-1, false).items<double>());
  out.writeln("lambda diff  =", st::dominant(treatments).lambda.sub(st::dominant(a).lambda).items<double>());
}
```

Output

```text
shape = [3, 3, 3]
sum per lane = [-0.282897, 0.000000, 0.282897]
lambda diff  = [-0.282897, 0.000000, 0.282897]
```
<!-- /example -->

## See Also

- [`structured::sensitivity`](../structured/sensitivity.md) is the building block.
- [`demography::lambda_gradient`](lambda_gradient.md) differentiates `lambda` with respect to underlying parameters.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="life_table.html">
    <span class="label">Previous</span>
    <span class="title">life_table</span>
  </a>
  <a class="next-link" href="tuljapurkar.html">
    <span class="label">Next</span>
    <span class="title">tuljapurkar</span>
  </a>
</div>
<!-- apiref:nav:end -->
