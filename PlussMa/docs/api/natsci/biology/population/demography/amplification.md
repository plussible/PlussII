# `demo::amplification`

[Back to Demography](../demography.md)

The largest transient growth of a stage model relative to its long-run growth.

## Signature

```cpp
demography::Amplification demography::amplification(
    const pluss::Series& matrix,
    std::int64_t horizon);
```

## What It Does

A population can grow or shrink for a while before the dominant eigenvalue takes over. The amplification at step `t` is the largest singular value of `(A / lambda)^t`: the largest factor by which an initial vector of unit length can exceed the asymptotic growth after `t` steps. `first_step` is the amplification at `t = 1` (one plus the reactivity) and `maximum` is the largest value found up to `horizon`.

## Parameters

`matrix`
: Non-negative projection matrix, `[k, k]` or `[..., k, k]`.

`horizon`
: Last step examined, at least 1. Raise it until `time_of_maximum` stops changing.

## Returns

A `demography::Amplification` with fields:

| Field | Type | Meaning |
|---|---|---|
| `first_step` | `Series` | Amplification at `t = 1`. |
| `maximum` | `Series` | Largest amplification over `t = 1..horizon`. |
| `time_of_maximum` | `Series` | The step at which it occurs. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `horizon` is below 1.

## Practical Examples

### Example 1

A non-normal two-stage matrix with eigenvalues 0.1 and 0.9: the amplification rises above its first-step value, peaks, and settles at a lower long-run level.

<!-- example: natsci/reference/demography/amplification_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.1, 5.0, 0.0, 0.9}).reshape({2, 2});
  const auto amp = demo::amplification(a, 60);
  out.writeln("first-step amplification =", amp.first_step.item<double>());
  out.writeln("maximum amplification    =", amp.maximum.item<double>(), " at step", amp.time_of_maximum.item<double>());
}
```

Output

```text
first-step amplification = 5.6459
maximum amplification    = 6.3295  at step 18.0000
```
<!-- /example -->

### Example 2

A symmetric matrix is normal, so there is no transient growth beyond the first step: the maximum is the first-step value.

<!-- example: natsci/reference/demography/amplification_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.6, 0.2, 0.2, 0.5}).reshape({2, 2});
  const auto amp = demo::amplification(a, 20);
  out.writeln("first step =", amp.first_step.item<double>(), " maximum =", amp.maximum.item<double>());
}
```

Output

```text
first step = 1.0000  maximum = 1.0000
```
<!-- /example -->

### Example 3

Lanes, and the horizon: three matrices with increasing coupling, searched to horizon 1 and to 60; a horizon below 1 is rejected.

<!-- example: natsci/reference/demography/amplification_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.1, 1.0, 0.0, 0.9,  0.1, 3.0, 0.0, 0.9,  0.1, 5.0, 0.0, 0.9}).reshape({3, 2, 2});
  out.writeln("horizon 1 :", demo::amplification(a, 1).maximum.items<double>());
  out.writeln("horizon 60:", demo::amplification(a, 60).maximum.items<double>());
  try {
    demo::amplification(a, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
horizon 1 : [1.4971, 3.4817, 5.6459]
horizon 60: [1.6008, 3.8810, 6.3295]
natsci: amplification: horizon must be positive
```
<!-- /example -->

## See Also

- [`demography::damping_ratio`](damping_ratio.md) is the long-run rate of convergence.
- [`structured::project`](../structured/project.md) shows the transient directly.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="quasi_extinction_probability.html">
    <span class="label">Previous</span>
    <span class="title">quasi_extinction_probability</span>
  </a>
  <a class="next-link" href="lambda_gradient.html">
    <span class="label">Next</span>
    <span class="title">lambda_gradient</span>
  </a>
</div>
<!-- apiref:nav:end -->
