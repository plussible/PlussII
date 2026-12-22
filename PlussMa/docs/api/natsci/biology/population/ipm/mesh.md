# `ipm::mesh`

[Back to Integral projection models](../ipm.md)

The midpoints and width of the cells that discretise a size range.

## Signature

```cpp
ipm::Mesh ipm::mesh(
    double lower,
    double upper,
    std::int64_t n,
    const pluss::Config& cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
```

## What It Does

An integral projection model replaces an integral over size `z` by a sum over `n` cells of equal width. The midpoint rule places the node of each cell at its centre, `z_i = lower + (i + 1/2) h`. Call this first; the same mesh is then used to discretise the kernel and to read the densities back as functions of size.

## Parameters

`lower`, `upper`
: The ends of the size range, `upper > lower`. Choose them so that almost no individual grows beyond them; mass that does is lost.

`n`
: Number of cells, at least 2. More cells reduce the midpoint error, which falls quickly for smooth kernels, and make the matrix larger.

`cfg`
: Element type and platform of the nodes; Float64 by default.

## Returns

`ipm::Mesh` with fields:

| Field | Type | Meaning |
|---|---|---|
| `nodes` | `Series` `[n]` | The midpoints of the `n` cells. |
| `h` | `double` | Cell width `(upper - lower) / n`. |
| `lower`, `upper` | `double` | The ends of the size range. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `upper <= lower` or `n < 2`.

## Practical Examples

### Example 1

A mesh of five cells on `[0, 10]`: nodes at 1, 3, 5, 7, 9 and width 2.

<!-- example: natsci/reference/ipm/mesh_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mesh = ipm::mesh(0.0, 10.0, 5);
  out.writeln("nodes =", mesh.nodes.items<double>());
  out.writeln("h =", mesh.h, " range", mesh.lower, "to", mesh.upper);
}
```

Output

```text
nodes = [1.0000, 3.0000, 5.0000, 7.0000, 9.0000]
h = 2.0000  range 0.0000 to 10.0000
```
<!-- /example -->

### Example 2

The midpoint rule integrates a smooth function with error that falls as the mesh refines: `integral of exp(-z^2/2)` over `[-8, 8]` against `sqrt(2 pi)`.

<!-- example: natsci/reference/ipm/mesh_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  for (std::int64_t n : {4, 8, 16, 32}) {
    const auto mesh = ipm::mesh(-8.0, 8.0, n);
    const double integral = mesh.nodes.square().mul(-0.5).exp().sum().item<double>() * mesh.h;
    out.writeln("n =", n, " error =", std::abs(integral - std::sqrt(2.0 * std::numbers::pi)));
  }
}
```

Output

```text
n = 4  error = 1.42e+00
n = 8  error = 3.61e-02
n = 16  error = 1.34e-08
n = 32  error = 1.33e-15
```
<!-- /example -->

### Example 3

Invalid ranges and sizes are reported as `pluss::Error`.

<!-- example: natsci/reference/ipm/mesh_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    ipm::mesh(5.0, 5.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    ipm::mesh(0.0, 5.0, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: ipm::mesh: need upper > lower and at least two points
natsci: ipm::mesh: need upper > lower and at least two points
```
<!-- /example -->

## See Also

- [`ipm::discretize`](discretize.md) turns a kernel into a matrix on the mesh.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="discretize.html">
    <span class="label">Next</span>
    <span class="title">discretize</span>
  </a>
</div>
<!-- apiref:nav:end -->
