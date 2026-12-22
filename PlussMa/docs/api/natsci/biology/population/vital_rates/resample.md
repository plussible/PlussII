# `vr::resample`

[Back to Vital rates to projection](../vital_rates.md)

Draw the index matrix of a case-resampling bootstrap.

## Signature

```cpp
pluss::Series vr::resample(
    std::int64_t replicates,
    std::int64_t n,
    std::uint64_t seed = 0);
```

## What It Does

Each row holds `n` indices drawn uniformly with replacement from `0 .. n - 1`: one bootstrap replicate. [`vr::bootstrap_lambda`](bootstrap_lambda.md) takes such matrices for the individuals and for the recruits. Drawing them in a separate call lets a result be reproduced exactly by passing the same matrix back, or lets you build the matrices another way.

## Parameters

`replicates`
: Number of rows (bootstrap replicates).

`n`
: Number of indices per row: the number of individuals, or of recruits.

`seed`
: Random seed; 0 draws a fresh one, a fixed value repeats the matrix.

## Returns

A Float64 `Series` `[replicates, n]` of whole-number indices.

## Errors

None are raised.

## Practical Examples

### Example 1

A small matrix: three replicates of five indices.

<!-- example: natsci/reference/vital_rates/resample_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto rows = vr::resample(3, 5, 4);
  out.writeln("shape =", rows.sizes());
  for (int r = 0; r < 3; ++r)
    out.writeln(rows.select(0, r).items<double>());
}
```

Output

```text
shape = [3, 5]
[2, 4, 4, 2, 1]
[2, 4, 2, 0, 2]
[3, 3, 2, 3, 4]
```
<!-- /example -->

### Example 2

The same seed gives the same matrix and a different seed a different one.

<!-- example: natsci/reference/vital_rates/resample_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  out.writeln("same seed, largest difference =", vr::resample(20, 100, 9).sub(vr::resample(20, 100, 9)).abs().amax().item<double>());
  out.writeln("other seed, largest difference =", vr::resample(20, 100, 9).sub(vr::resample(20, 100, 10)).abs().amax().item<double>());
}
```

Output

```text
same seed, largest difference = 0
other seed, largest difference = 98
```
<!-- /example -->

### Example 3

Drawing with replacement leaves about `1 - 1/e = 63.2%` of the individuals in each replicate: the observed fraction over 40 replicates of 300.

<!-- example: natsci/reference/vital_rates/resample_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const std::int64_t n = 300, replicates = 40;
  const auto rows = vr::resample(replicates, n, 12);
  const auto ids = pluss::series::arange(0.0, 1.0 * n, 1.0, pluss::ScalarType::Float64);
  const auto drawn = rows.unsqueeze(-1).eq(ids).any(1);
  out.writeln("fraction drawn =", drawn.to(pluss::ScalarType::Float64).mean().item<double>(), " exact", 1.0 - std::exp(-1.0));
  out.writeln("smallest and largest index =", rows.amin().item<double>(), rows.amax().item<double>());
}
```

Output

```text
fraction drawn = 0.6316  exact 0.6321
smallest and largest index = 0.0000 299.0000
```
<!-- /example -->

## See Also

- [`vr::bootstrap_lambda`](bootstrap_lambda.md) consumes the matrices.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="analyze.html">
    <span class="label">Previous</span>
    <span class="title">analyze</span>
  </a>
  <a class="next-link" href="bootstrap_lambda.html">
    <span class="label">Next</span>
    <span class="title">bootstrap_lambda</span>
  </a>
</div>
<!-- apiref:nav:end -->
