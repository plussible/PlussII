# `st::leslie`

[Back to Structured populations](../structured.md)

Build the Leslie projection matrix from stage fertilities and survivals.

## Signature

```cpp
pluss::Series st::leslie(
    const pluss::Series& fertility,
    const pluss::Series& survival);
```

## What It Does

A Leslie matrix projects a population over one time step: the first row holds the fertilities `F_i` and the subdiagonal holds the survivals `S_i`, with zeros elsewhere:

```{math}
L = \begin{pmatrix} F_1 & F_2 & \cdots & F_k \\ S_1 & 0 & & \\ & \ddots & \ddots & \\ & & S_{k-1} & 0 \end{pmatrix}.
```

Call it to turn vital rates into the matrix that [`structured::project`](project.md) and [`structured::dominant`](dominant.md) use. Leading axes are independent lanes, so a batch of vital-rate sets gives a batch of matrices in one call.

## Parameters

`fertility`
: Fertilities `[..., k]`, finite and non-negative. The last axis is the number of stages `k`.

`survival`
: Survivals `[..., k-1]`, finite and in `[0, 1]`. Entry `i` is the fraction of stage `i` that reaches stage `i + 1`.

## Returns

A `Series` of shape `[..., k, k]`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `survival` does not have `k - 1` entries, when either input is negative or not finite, or when a survival exceeds 1. The message names the argument.

## Practical Examples

### Example 1

A four-stage population: the fertilities fill the first row and the survivals the subdiagonal.

<!-- example: natsci/reference/structured/leslie_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto m = st::leslie(pluss::make_series({0.0, 1.2, 2.5, 1.0}), pluss::make_series({0.6, 0.5, 0.3}));
  out.writeln("shape =", m.sizes());
  for (int i = 0; i < 4; ++i)
    out.writeln(m.select(0, i).items<double>());
}
```

Output

```text
shape = [4, 4]
[0.00, 1.20, 2.50, 1.00]
[0.60, 0.00, 0.00, 0.00]
[0.00, 0.50, 0.00, 0.00]
[0.00, 0.00, 0.30, 0.00]
```
<!-- /example -->

### Example 2

Leading axes are lanes: two sets of vital rates give two matrices in one call.

<!-- example: natsci/reference/structured/leslie_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto fertility = pluss::make_series({0.0, 2.0, 0.0, 3.0}).reshape({2, 2});
  const auto survival = pluss::make_series({0.5, 0.25}).reshape({2, 1});
  const auto m = st::leslie(fertility, survival);
  out.writeln("shape =", m.sizes());
  out.writeln("lane 0 =", m.select(0, 0).flatten().items<double>());
  out.writeln("lane 1 =", m.select(0, 1).flatten().items<double>());
}
```

Output

```text
shape = [2, 2, 2]
lane 0 = [0.00, 2.00, 0.50, 0.00]
lane 1 = [0.00, 3.00, 0.25, 0.00]
```
<!-- /example -->

### Example 3

Inputs are checked: a survival above 1 and a wrong survival length are both rejected.

<!-- example: natsci/reference/structured/leslie_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    st::leslie(pluss::make_series({0.0, 1.0, 2.0}), pluss::make_series({0.5, 1.5}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    st::leslie(pluss::make_series({0.0, 1.0, 2.0}), pluss::make_series({0.5}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: leslie: survival must not exceed 1
natsci: leslie: survival must have k-1 entries
```
<!-- /example -->

## See Also

- [`structured::project`](project.md) advances a population with the matrix.
- [`structured::dominant`](dominant.md) finds its growth rate and stable distribution.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="project.html">
    <span class="label">Next</span>
    <span class="title">project</span>
  </a>
</div>
<!-- apiref:nav:end -->
