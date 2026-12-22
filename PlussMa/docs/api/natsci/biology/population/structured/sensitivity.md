# `st::sensitivity`

[Back to Structured populations](../structured.md)

The sensitivity of the growth rate to each matrix entry.

## Signature

```cpp
pluss::Series st::sensitivity(
    const structured::Eigen& e);
```

## What It Does

The sensitivity of `lambda` to an entry `a_ij` is the derivative `d lambda / d a_ij`. It follows from the eigenvectors:

```{math}
s_{ij} = \frac{w_i\, v_j}{\langle w, v \rangle},
```

with `w` the left and `v` the right eigenvector. Call it to see which vital rate a one-unit change would move `lambda` most, including entries that are zero in the matrix, which the formula still assigns a value to.

## Parameters

`e`
: The result of [`structured::dominant`](dominant.md).

## Returns

A `Series` of shape `[..., k, k]` with `d lambda / d a_ij`.

## Errors

None are raised.

## Practical Examples

### Example 1

The two-stage matrix: the sensitivities are the products of the left and right eigenvector entries.

<!-- example: natsci/reference/structured/sensitivity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto m = pluss::make_series({0.0, 2.0, 0.5, 0.0}).reshape({2, 2});
  const auto s = st::sensitivity(st::dominant(m));
  for (int i = 0; i < 2; ++i)
    out.writeln(s.select(0, i).items<double>());
}
```

Output

```text
[0.500000, 0.250000]
[1.000000, 0.500000]
```
<!-- /example -->

### Example 2

The identity `sum a_ij s_ij = lambda` holds for every matrix, because it is the eigenvalue equation weighted by the left vector.

<!-- example: natsci/reference/structured/sensitivity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  const auto e = st::dominant(m);
  const auto s = st::sensitivity(e);
  out.writeln("sum a_ij s_ij =", m.mul(s).sum().item<double>());
  out.writeln("lambda        =", e.lambda.item<double>());
}
```

Output

```text
sum a_ij s_ij = 1.18923973
lambda        = 1.18923973
```
<!-- /example -->

### Example 3

Which transition matters most: the sensitivities of a Leslie matrix fall with age, and the largest belongs to the first-year survival.

<!-- example: natsci/reference/structured/sensitivity_3.cpp -->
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
  const auto s = st::sensitivity(st::dominant(m));
  out.writeln("fertility sensitivities =", s.select(0, 0).items<double>());
  out.writeln("survival sensitivities  =", pluss::make_series({s.select(0, 1).select(0, 0).item<double>(), s.select(0, 2).select(0, 1).item<double>(), s.select(0, 3).select(0, 2).item<double>()}).items<double>());
}
```

Output

```text
fertility sensitivities = [0.3943, 0.1990, 0.0836, 0.0211]
survival sensitivities  = [0.7816, 0.4604, 0.0703]
```
<!-- /example -->

## See Also

- [`structured::elasticity`](elasticity.md) is the proportional version.
- [`structured::dominant`](dominant.md) supplies the eigenvectors.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dominant.html">
    <span class="label">Previous</span>
    <span class="title">dominant</span>
  </a>
  <a class="next-link" href="elasticity.html">
    <span class="label">Next</span>
    <span class="title">elasticity</span>
  </a>
</div>
<!-- apiref:nav:end -->
