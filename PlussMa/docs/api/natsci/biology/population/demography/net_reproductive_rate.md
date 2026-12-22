# `demo::net_reproductive_rate`

[Back to Demography](../demography.md)

The expected lifetime offspring of a newborn, `R0`, from a stage model.

## Signature

```cpp
pluss::Series demography::net_reproductive_rate(
    const pluss::Series& matrix,
    const pluss::Series& fertility_mask);
```

## What It Does

Splits the matrix into fertilities `F` and transitions `T`, and returns the dominant eigenvalue of `F (I - T)^-1`: the average number of offspring an individual produces over its life, per generation. `R0 > 1` goes with `lambda > 1`, and `R0 = 1` with `lambda = 1`. Unlike `lambda` it is a per-generation quantity; the generation time is `ln R0 / ln lambda`.

## Parameters

`matrix`
: Projection matrix `[k, k]` or `[..., k, k]`, non-negative.

`fertility_mask`
: A `[k, k]` array that is 1 where an entry of the matrix is a fertility and 0 where it is a transition. The split is `F = matrix * mask` and `T = matrix - F`; the survival, growth and stasis entries must be in `T`.

## Returns

A `Series` of shape `[...]`, one `R0` per lane.

## Errors

Raises `pluss::Error` when the matrix is not square or has a negative entry, and the inverse reports a singular `I - T`.

## Practical Examples

### Example 1

A newborn that waits in stage 1, survives to stage 2 with probability 0.5 and then lives a geometric time producing 2 offspring per step has `R0 = 0.5 x 2 x 2 = 2`.

<!-- example: natsci/reference/demography/net_reproductive_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.0, 2.0, 0.5, 0.5}).reshape({2, 2});
  const auto mask = pluss::make_series({0.0, 1.0, 0.0, 0.0}).reshape({2, 2});
  out.writeln("R0 =", demo::net_reproductive_rate(a, mask).item<double>(), " exact 2");
}
```

Output

```text
R0 = 2.000000  exact 2
```
<!-- /example -->

### Example 2

The sign of `R0 - 1` agrees with the sign of `lambda - 1`: three populations with growing fertility.

<!-- example: natsci/reference/demography/net_reproductive_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto mask = pluss::make_series({0.0, 1.0, 0.0, 0.0}).reshape({2, 2});
  for (double f : {0.5, 1.0, 2.0}) {
    const auto a = pluss::make_series({0.0, f, 0.5, 0.5}).reshape({2, 2});
    out.writeln("fertility =", f, " R0 =", demo::net_reproductive_rate(a, mask).item<double>(), " lambda =", st::dominant(a).lambda.item<double>());
  }
}
```

Output

```text
fertility = 0.5000  R0 = 0.5000  lambda = 0.8090
fertility = 1.0000  R0 = 1.0000  lambda = 1.0000
fertility = 2.0000  R0 = 2.0000  lambda = 1.2808
```
<!-- /example -->

### Example 3

The three-stage population: `R0`, `lambda` and the generation time `ln R0 / ln lambda`.

<!-- example: natsci/reference/demography/net_reproductive_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto r0 = demo::net_reproductive_rate(a, mask);
  const auto lambda = st::dominant(a).lambda;
  out.writeln("R0 =", r0.item<double>(), " lambda =", lambda.item<double>(), " generation time =", r0.log().div(lambda.log()).item<double>());
}
```

Output

```text
R0 = 5.1429  lambda = 1.4145  generation time = 4.7225
```
<!-- /example -->

## See Also

- [`demography::fundamental_matrix`](fundamental_matrix.md) gives the lifetime part.
- [`structured::dominant`](../structured/dominant.md) gives `lambda`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fundamental_matrix.html">
    <span class="label">Previous</span>
    <span class="title">fundamental_matrix</span>
  </a>
  <a class="next-link" href="damping_ratio.html">
    <span class="label">Next</span>
    <span class="title">damping_ratio</span>
  </a>
</div>
<!-- apiref:nav:end -->
