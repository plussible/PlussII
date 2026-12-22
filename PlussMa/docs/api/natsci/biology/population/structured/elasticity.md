# `st::elasticity`

[Back to Structured populations](../structured.md)

The proportional sensitivity of the growth rate to each matrix entry.

## Signature

```cpp
pluss::Series st::elasticity(
    const pluss::Series& matrix,
    const structured::Eigen& e);
```

## What It Does

The elasticity of `lambda` to `a_ij` is the proportional change in `lambda` for a proportional change in `a_ij`:

```{math}
e_{ij} = \frac{a_{ij}}{\lambda}\, s_{ij}.
```

Elasticities are non-negative and sum to 1 over the whole matrix, so they read as the share of the growth rate carried by each transition, and rates measured in different units can be compared. Entries that are zero in the matrix have elasticity zero.

## Parameters

`matrix`
: The matrix that `e` was computed from, `[..., k, k]`.

`e`
: The result of [`structured::dominant`](dominant.md) for that matrix.

## Returns

A `Series` shaped like `matrix`.

## Errors

None are raised.

## Practical Examples

### Example 1

The elasticities of the two-stage matrix sum to 1; each nonzero entry carries half.

<!-- example: natsci/reference/structured/elasticity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto m = pluss::make_series({0.0, 2.0, 0.5, 0.0}).reshape({2, 2});
  const auto ee = st::elasticity(m, st::dominant(m));
  for (int i = 0; i < 2; ++i)
    out.writeln(ee.select(0, i).items<double>());
  out.writeln("sum =", ee.sum().item<double>());
}
```

Output

```text
[0.000000, 0.500000]
[0.500000, 0.000000]
sum = 1.000000
```
<!-- /example -->

### Example 2

A four-stage Leslie matrix: zero entries have zero elasticity, and the total is 1.

<!-- example: natsci/reference/structured/elasticity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  const auto ee = st::elasticity(m, st::dominant(m));
  for (int i = 0; i < 4; ++i)
    out.writeln(ee.select(0, i).items<double>());
  out.writeln("sum =", ee.sum().item<double>());
}
```

Output

```text
[0.0000, 0.2008, 0.1758, 0.0177]
[0.3943, 0.0000, 0.0000, 0.0000]
[0.0000, 0.1936, 0.0000, 0.0000]
[0.0000, 0.0000, 0.0177, 0.0000]
sum = 1.0000
```
<!-- /example -->

### Example 3

Lanes: three matrices give three elasticity arrays, and the sum over the last two axes is 1 in every lane.

<!-- example: natsci/reference/structured/elasticity_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0,  0.0, 0.8, 1.5, 0.5,  0.0, 2.0, 3.0, 1.5}).reshape({3, 4});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3,  0.6, 0.5, 0.3,  0.6, 0.5, 0.3}).reshape({3, 3});
  const auto m = st::leslie(fertility, survival);
  const auto ee = st::elasticity(m, st::dominant(m));
  out.writeln("shape =", ee.sizes());
  out.writeln("sum per lane =", ee.sum(-1, false).sum(-1, false).items<double>());
}
```

Output

```text
shape = [3, 4, 4]
sum per lane = [1.00000000, 1.00000000, 1.00000000]
```
<!-- /example -->

## See Also

- [`structured::sensitivity`](sensitivity.md) is the absolute version.
- [`structured::dominant`](dominant.md) supplies the eigenvectors.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sensitivity.html">
    <span class="label">Previous</span>
    <span class="title">sensitivity</span>
  </a>
</div>
<!-- apiref:nav:end -->
