# `st::project`

[Back to Structured populations](../structured.md)

Advance a stage-structured population a number of steps, `n(t + steps) = M^steps n(t)`.

## Signature

```cpp
pluss::Series st::project(
    const pluss::Series& matrix,
    const pluss::Series& n,
    std::int64_t steps);
```

## What It Does

Multiplies the population vector by the projection matrix `steps` times. Use it to forecast the stage structure over a horizon or to watch the vector settle onto the stable distribution. Matrix and state share leading axes, or the matrix is a single `[k, k]` shared by every lane of `n`.

## Parameters

`matrix`
: Projection matrix, `[k, k]` or `[..., k, k]`.

`n`
: Initial population `[..., k]`.

`steps`
: Number of projection steps, zero or more.

## Returns

A `Series` shaped like `n`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `matrix` is not square or `steps` is negative.

## Practical Examples

### Example 1

Projecting a four-stage population: the total grows and the ratio of successive totals approaches the dominant eigenvalue.

<!-- example: natsci/reference/structured/project_1.cpp -->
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
  const auto n0 = pluss::make_series({100.0, 0.0, 0.0, 0.0});
  const auto lambda = st::dominant(m).lambda;
  for (int steps : {0, 1, 5, 20, 40}) {
    const auto total = st::project(m, n0, steps).sum();
    const auto next = st::project(m, n0, steps + 1).sum();
    out.writeln("steps =", steps, " total =", total.item<double>(), " growth =", next.div(total).item<double>());
  }
  out.writeln("lambda =", lambda.item<double>());
}
```

Output

```text
steps = 0  total = 100.0000  growth = 0.6000
steps = 1  total = 60.0000  growth = 1.7000
steps = 5  total = 173.4840  growth = 1.1317
steps = 20  total = 2234.8412  growth = 1.1893
steps = 40  total = 71557.3661  growth = 1.1892
lambda = 1.1892
```
<!-- /example -->

### Example 2

Many populations at once: three initial vectors projected with one shared matrix.

<!-- example: natsci/reference/structured/project_2.cpp -->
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
  const auto n0 = pluss::make_series({100.0, 0.0, 0.0, 0.0,  0.0, 50.0, 0.0, 0.0,  10.0, 10.0, 10.0, 10.0}).reshape({3, 4});
  const auto n = st::project(m, n0, 30);
  out.writeln("shape =", n.sizes());
  out.writeln("stage shares (lane 0) =", n.select(0, 0).div(n.select(0, 0).sum()).items<double>());
  out.writeln("stage shares (lane 2) =", n.select(0, 2).div(n.select(0, 2).sum()).items<double>());
  out.writeln("stable distribution   =", st::dominant(m).right.items<double>());
}
```

Output

```text
shape = [3, 4]
stage shares (lane 0) = [0.5649, 0.2850, 0.1198, 0.0302]
stage shares (lane 2) = [0.5649, 0.2850, 0.1198, 0.0302]
stable distribution   = [0.5649, 0.2850, 0.1198, 0.0302]
```
<!-- /example -->

### Example 3

Invalid input is reported as `pluss::Error`: a negative step count.

<!-- example: natsci/reference/structured/project_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  try {
    st::project(m, pluss::make_series({1.0, 0.0, 0.0, 0.0}), -1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: project: steps must be non-negative
```
<!-- /example -->

## See Also

- [`structured::leslie`](leslie.md) builds a matrix.
- [`structured::dominant`](dominant.md) gives the long-run growth rate that the projection approaches.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="leslie.html">
    <span class="label">Previous</span>
    <span class="title">leslie</span>
  </a>
  <a class="next-link" href="dominant.html">
    <span class="label">Next</span>
    <span class="title">dominant</span>
  </a>
</div>
<!-- apiref:nav:end -->
