# `sp::box`

[Back to Reaction-diffusion](../reaction_diffusion.md)

A rectangular grid of cells with one boundary condition on every side.

## Signature

```cpp
sp::Grid sp::box(
    std::vector<std::int64_t> cells,
    std::vector<double> lengths,
    sp::Boundary b = sp::Boundary::Neumann);
```

## What It Does

Builds the grid of a reaction-diffusion problem: one to three axes, each with a number of cells and a length, all with the same boundary condition `b` on both ends of every axis. Values at the cell centres are the unknowns. To mix conditions or to prescribe a flux or a value, change the fields of the axes afterwards.

`sp::Grid` with a field `axes`, one `sp::Axis` per spatial axis (one to three). `sp::Axis` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `cells` | `std::int64_t` | 0 | Number of cells along the axis, at least 3. |
| `length` | `double` | 1 | Length of the axis; the cell width is `length / cells`. |
| `lower`, `upper` | `sp::Boundary` | `Neumann` | The boundary condition at each end: `Periodic` wraps the axis to the other end (set both ends to it), `Neumann` fixes the outward normal derivative (no flux when the value is 0), `Dirichlet` fixes the value on the boundary. |
| `lower_value`, `upper_value` | `double` | 0 | The outward normal derivative for `Neumann` or the boundary value for `Dirichlet`. |

Calls such as `grid.axes[0].upper = sp::Boundary::Dirichlet` set the fields of an axis after [`sp::box`](box.md) has made it. A state lives on the cell centres; it carries the spatial axes last, with the species axis before them and any lanes in front: `[..., S, n_1, n_2, n_3]`.

## Parameters

`cells`
: Number of cells on each axis, one to three entries, each at least 3.

`lengths`
: Length of each axis, positive, the same count as `cells`.

`b`
: The boundary condition on every end: `sp::Boundary::Periodic`, `sp::Boundary::Neumann` or `sp::Boundary::Dirichlet`.

## Returns

`sp::Grid`, see the fields above.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when there are no axes or more than three, the counts differ, a count is below 3 or a length is not positive.

## Practical Examples

### Example 1

A one-dimensional grid of 50 cells on a length of 10 with the default no-flux ends: the cell width is 0.2.

<!-- example: natsci/reference/reaction_diffusion/box_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto g = sp::box({50}, {10.0});
  out.writeln("dimensions =", g.dim(), " cells =", g.axes[0].cells, " cell width =", g.axes[0].spacing());
  out.writeln("ends are Neumann:", g.axes[0].lower == sp::Boundary::Neumann, g.axes[0].upper == sp::Boundary::Neumann);
}
```

Output

```text
dimensions = 1  cells = 50  cell width = 0.2000
ends are Neumann: true true
```
<!-- /example -->

### Example 2

A periodic two-dimensional grid, 20 by 30 cells on a 2 by 3 domain: the cells are square, 0.1 wide.

<!-- example: natsci/reference/reaction_diffusion/box_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto g = sp::box({20, 30}, {2.0, 3.0}, sp::Boundary::Periodic);
  out.writeln("dimensions =", g.dim());
  out.writeln("cell widths =", g.axes[0].spacing(), g.axes[1].spacing());
  out.writeln("periodic:", g.axes[0].lower == sp::Boundary::Periodic, g.axes[1].upper == sp::Boundary::Periodic);
}
```

Output

```text
dimensions = 2
cell widths = 0.1000 0.1000
periodic: true true
```
<!-- /example -->

### Example 3

Mixed conditions: a rod held at 0 at the left (Dirichlet), and with a prescribed outward flux 2 at the right (Neumann), set on the fields of its axis.

<!-- example: natsci/reference/reaction_diffusion/box_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  auto g = sp::box({40}, {4.0});
  g.axes[0].lower = sp::Boundary::Dirichlet;
  g.axes[0].lower_value = 0.0;
  g.axes[0].upper = sp::Boundary::Neumann;
  g.axes[0].upper_value = 2.0;
  out.writeln("left is Dirichlet:", g.axes[0].lower == sp::Boundary::Dirichlet, " value =", g.axes[0].lower_value);
  out.writeln("right is Neumann:", g.axes[0].upper == sp::Boundary::Neumann, " outward derivative =", g.axes[0].upper_value);
}
```

Output

```text
left is Dirichlet: true  value = 0.0000
right is Neumann: true  outward derivative = 2.0000
```
<!-- /example -->

### Example 4

An axis with fewer than three cells is rejected.

<!-- example: natsci/reference/reaction_diffusion/box_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    sp::box({2}, {1.0});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: spatial::box: need at least three cells and a positive length per axis
```
<!-- /example -->

## See Also

- [`sp::laplacian`](laplacian.md) and [`sp::integrate`](integrate.md) take the grid.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="laplacian.html">
    <span class="label">Next</span>
    <span class="title">laplacian</span>
  </a>
</div>
<!-- apiref:nav:end -->
