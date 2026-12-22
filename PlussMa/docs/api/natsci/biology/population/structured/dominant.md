# `st::dominant`

[Back to Structured populations](../structured.md)

The dominant eigenvalue of a projection matrix with its stable distribution and reproductive values.

## Signature

```cpp
structured::Eigen st::dominant(
    const pluss::Series& matrix,
    std::int64_t max_iterations = 20000,
    double tolerance = 1e-14);
```

## What It Does

The long-run behaviour of a stage-structured population is set by the dominant eigenvalue `lambda` of its matrix: the population grows by that factor each step once the stage distribution has settled on the right eigenvector. The left eigenvector gives the reproductive value of each stage. The function uses shifted power iteration on `M` and its transpose, which converges for any non-negative matrix including Leslie matrices whose eigenvalues share a modulus, and needs no general eigensolver.

## Parameters

`matrix`
: Non-negative projection matrix, `[k, k]` or `[..., k, k]`.

`max_iterations`
: Power-iteration limit. Raise it for matrices whose leading eigenvalues are close; if the limit is reached `converged` is false.

`tolerance`
: Stop when the eigenvector changes by less than this between checks. A looser value stops sooner.

## Returns

`structured::Eigen` with fields:

| Field | Type | Meaning |
|---|---|---|
| `lambda` | `Series` | The dominant eigenvalue, shaped like the matrix without its last two axes. |
| `right` | `Series` | The right eigenvector `[..., k]`, scaled to sum to 1: the stable stage distribution. |
| `left` | `Series` | The left eigenvector `[..., k]`, scaled so that `left . right = 1`: the reproductive values. |
| `iterations` | `std::int64_t` | Power iterations used, the larger of the two runs. |
| `converged` | `bool` | True when both eigenvectors met the tolerance. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `matrix` is not square or has a negative or non-finite entry.

## Practical Examples

### Example 1

A two-stage matrix whose eigenvalue is exactly 1: the right eigenvector is `(2/3, 1/3)` and the left is `(3/4, 3/2)`.

<!-- example: natsci/reference/structured/dominant_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto m = pluss::make_series({0.0, 2.0, 0.5, 0.0}).reshape({2, 2});
  const auto e = st::dominant(m);
  out.writeln("lambda    =", e.lambda.item<double>());
  out.writeln("right     =", e.right.items<double>());
  out.writeln("left      =", e.left.items<double>());
  out.writeln("converged =", e.converged);
}
```

Output

```text
lambda    = 1.00000000
right     = [0.66666667, 0.33333333]
left      = [0.75000000, 1.50000000]
converged = true
```
<!-- /example -->

### Example 2

A four-stage Leslie matrix: the eigenpair satisfies `M v = lambda v` to rounding.

<!-- example: natsci/reference/structured/dominant_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  const auto e = st::dominant(m);
  const auto residual = m.matmul(e.right.unsqueeze(-1)).squeeze(-1).sub(e.right.mul(e.lambda));
  out.writeln("lambda        =", e.lambda.item<double>());
  out.writeln("stable stages =", e.right.items<double>());
  out.writeln("repro. values =", e.left.items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("|M v - lambda v| =", residual.abs().amax().item<double>());
}
```

Output

```text
lambda        = 1.189240
stable stages = [0.564922, 0.285017, 0.119832, 0.030229]
repro. values = [0.698036, 1.383554, 1.615468, 0.586960]
|M v - lambda v| = 2.8e-17
```
<!-- /example -->

### Example 3

Lanes and the iteration limit: a batch of three matrices at once, then the same matrix with the limit set to one iteration, which leaves `converged` false.

<!-- example: natsci/reference/structured/dominant_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0,  0.0, 0.8, 1.5, 0.5,  0.0, 2.0, 3.0, 1.5}).reshape({3, 4});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3,  0.6, 0.5, 0.3,  0.6, 0.5, 0.3}).reshape({3, 3});
  const auto m = st::leslie(fertility, survival);
  const auto e = st::dominant(m);
  out.writeln("lambda =", e.lambda.items<double>(), " converged =", e.converged, " iterations =", e.iterations);
  const auto early = st::dominant(m, 1);
  out.writeln("with one iteration: converged =", early.converged);
}
```

Output

```text
lambda = [1.189240, 0.990142, 1.385590]  converged = true  iterations = 48
with one iteration: converged = false
```
<!-- /example -->

### Example 4

A matrix with a negative entry is rejected.

<!-- example: natsci/reference/structured/dominant_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    st::dominant(pluss::make_series({0.0, 1.0, -0.5, 0.0}).reshape({2, 2}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: dominant: matrix must be non-negative
```
<!-- /example -->

## See Also

- [`structured::sensitivity`](sensitivity.md) and [`structured::elasticity`](elasticity.md) use the result.
- [`structured::project`](project.md) shows the approach to the stable distribution.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="project.html">
    <span class="label">Previous</span>
    <span class="title">project</span>
  </a>
  <a class="next-link" href="sensitivity.html">
    <span class="label">Next</span>
    <span class="title">sensitivity</span>
  </a>
</div>
<!-- apiref:nav:end -->
