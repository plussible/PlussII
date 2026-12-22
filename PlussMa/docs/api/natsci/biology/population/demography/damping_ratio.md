# `demo::damping_ratio`

[Back to Demography](../demography.md)

How quickly a stage model converges to its stable distribution, `lambda_1 / |lambda_2|`.

## Signature

```cpp
pluss::Series demography::damping_ratio(
    const pluss::Series& matrix);
```

## What It Does

After a disturbance the stage distribution returns to its stable form at a rate set by the ratio of the two largest eigenvalue moduli. A large ratio means fast convergence, and a ratio near 1 means the oscillations from the initial state persist. The function removes the dominant pair and takes the spectral radius of the remainder. A matrix whose leading eigenvalues have the same modulus, such as a pure cycle, has damping ratio 1.

## Parameters

`matrix`
: Non-negative projection matrix, `[k, k]` or `[..., k, k]`.

## Returns

A `Series` of shape `[...]`.

## Errors

Raises `pluss::Error` when the matrix is not square or has a negative entry.

## Practical Examples

### Example 1

A two-stage matrix whose eigenvalues follow from the quadratic formula.

<!-- example: natsci/reference/demography/damping_ratio_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.5, 0.5, 0.3, 0.4}).reshape({2, 2});
  const double tr = 0.9, det = 0.5 * 0.4 - 0.5 * 0.3, root = std::sqrt(tr * tr - 4.0 * det);
  out.writeln("damping ratio =", demo::damping_ratio(a).item<double>());
  out.writeln("exact         =", (tr + root) / (tr - root));
}
```

Output

```text
damping ratio = 14.129225
exact         = 14.129225
```
<!-- /example -->

### Example 2

A pure cycle has tied moduli, so the ratio is 1: the stage distribution never settles.

<!-- example: natsci/reference/demography/damping_ratio_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto cycle = pluss::make_series({0.0, 2.0, 0.5, 0.0}).reshape({2, 2});
  out.writeln("damping ratio =", demo::damping_ratio(cycle).item<double>());
}
```

Output

```text
damping ratio = 1.000000
```
<!-- /example -->

### Example 3

Faster mixing, larger ratio: three matrices with increasing stage-to-stage movement.

<!-- example: natsci/reference/demography/damping_ratio_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.9, 0.1, 0.1, 0.9,   0.7, 0.3, 0.3, 0.7,   0.55, 0.45, 0.45, 0.55}).reshape({3, 2, 2});
  out.writeln("damping ratios =", demo::damping_ratio(a).items<double>());
}
```

Output

```text
damping ratios = [1.2500, 2.5000, 10.0000]
```
<!-- /example -->

## See Also

- [`structured::dominant`](../structured/dominant.md) gives `lambda_1`.
- [`demography::amplification`](amplification.md) describes transient growth on the way to the stable state.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="net_reproductive_rate.html">
    <span class="label">Previous</span>
    <span class="title">net_reproductive_rate</span>
  </a>
  <a class="next-link" href="life_table.html">
    <span class="label">Next</span>
    <span class="title">life_table</span>
  </a>
</div>
<!-- apiref:nav:end -->
