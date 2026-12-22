# `demo::fundamental_matrix`

[Back to Demography](../demography.md)

The fundamental matrix of the transient part of a stage model and the lifetimes it implies.

## Signature

```cpp
demography::Fundamental demography::fundamental_matrix(
    const pluss::Series& transitions);
```

## What It Does

Given the transition part `T` of a projection matrix (survival, growth and stasis, without births), the fundamental matrix `N = (I - T)^-1` has entry `N_ij` equal to the expected number of time steps an individual starting in stage `j` spends in stage `i` before dying. Column sums give the expected lifetime from each starting stage. Call it for life-span questions that the dominant eigenvalue does not answer.

## Parameters

`transitions`
: The transition matrix `T`, `[k, k]` or `[..., k, k]`, with column sums of at most 1 and some mortality so that `I - T` is invertible.

## Returns

A `demography::Fundamental` with fields:

| Field | Type | Meaning |
|---|---|---|
| `n` | `Series` | `N`, the expected time in stage `i` for a start in stage `j`. |
| `variance` | `Series` | Variance of that time. |
| `expected_lifetime` | `Series` | Column sums of `N`, shape `[..., k]`. |
| `lifetime_variance` | `Series` | Variance of the lifetime for each starting stage. |

## Errors

A singular `I - T`, which means an immortal stage, is reported by the inverse as a `pluss::Error`.

## Practical Examples

### Example 1

Two stages: stage 1 survives with probability 0.5 and stage 2 with 0.6, 30 percent of stage 1 moves to stage 2, and 10 percent of stage 2 returns to stage 1. The expected lifetimes are `N` column sums.

<!-- example: natsci/reference/demography/fundamental_matrix_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = pluss::make_series({0.5, 0.1, 0.3, 0.6}).reshape({2, 2});
  const auto f = demo::fundamental_matrix(t);
  out.writeln("N row 1 =", f.n.select(0, 0).items<double>());
  out.writeln("N row 2 =", f.n.select(0, 1).items<double>());
  out.writeln("expected lifetime =", f.expected_lifetime.items<double>());
  out.writeln("lifetime variance =", f.lifetime_variance.items<double>());
}
```

Output

```text
N row 1 = [2.3529, 0.5882]
N row 2 = [1.7647, 2.9412]
expected lifetime = [4.1176, 3.5294]
lifetime variance = [10.7612, 9.6194]
```
<!-- /example -->

### Example 2

A single stage with survival `s` has the geometric lifetime: mean `1 / (1 - s)` and variance `s / (1 - s)^2`. Three survivals in one call.

<!-- example: natsci/reference/demography/fundamental_matrix_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto s = pluss::make_series({0.5, 0.8, 0.9});
  const auto f = demo::fundamental_matrix(s.reshape({3, 1, 1}));
  out.writeln("s                 =", s.items<double>());
  out.writeln("expected lifetime =", f.expected_lifetime.flatten().items<double>(), " exact", s.neg().add(1.0).reciprocal().items<double>());
  out.writeln("lifetime variance =", f.lifetime_variance.flatten().items<double>(), " exact", s.div(s.neg().add(1.0).square()).items<double>());
}
```

Output

```text
s                 = [0.5000, 0.8000, 0.9000]
expected lifetime = [2.0000, 5.0000, 10.0000]  exact [2.0000, 5.0000, 10.0000]
lifetime variance = [2.0000, 20.0000, 90.0000]  exact [2.0000, 20.0000, 90.0000]
```
<!-- /example -->

### Example 3

A three-stage transition matrix from the example population: the expected lifetime of a newborn.

<!-- example: natsci/reference/demography/fundamental_matrix_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto f = demo::fundamental_matrix(a.sub(a.mul(mask)));
  out.writeln("expected lifetime by starting stage =", f.expected_lifetime.items<double>());
  out.writeln("time in each stage for a newborn    =", f.n.select(1, 0).items<double>());
}
```

Output

```text
expected lifetime by starting stage = [3.0000, 5.0000, 5.0000]
time in each stage for a newborn    = [1.0000, 0.5714, 1.4286]
```
<!-- /example -->

## See Also

- [`demography::net_reproductive_rate`](net_reproductive_rate.md) combines `N` with the fertilities.
- [`structured::leslie`](../structured/leslie.md) builds a matrix from vital rates.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="net_reproductive_rate.html">
    <span class="label">Next</span>
    <span class="title">net_reproductive_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
