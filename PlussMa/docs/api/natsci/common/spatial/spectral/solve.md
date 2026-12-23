# `spectral::solve`

[Back to Spectral tools on periodic grids](../spectral.md)

The periodic Poisson equation, solved directly in the Fourier basis.

## Signature

```cpp
pluss::Series spectral::solve(
    const pluss::Series& rhs,
    const spatial::PeriodicGrid& grid,
    bool wide);
```

## What It Does

Solves {math}`\nabla^2 u = f` for `u` on a periodic grid with the discrete Laplacian of `spatial::laplacian` (`wide = false`) or `spatial::wide_laplacian` (`wide = true`): one forward transform, one division by the eigenvalues of [`spectral::symbol`](symbol.md), one inverse transform. There is no iteration, and the answer is exact to rounding for the discrete operator. The solution is fixed only up to a constant (and for the wide stencil on even axes up to the alternating mode); those components are set to zero. The right-hand side should have no component in that null space; where it has, that component is dropped, and the solution satisfies the equation for the remainder.

## Parameters

`rhs`
: A real floating-point `Series` whose last `grid.dim()` axes are the grid shape; leading axes are independent problems.

`grid`
: The `spatial::PeriodicGrid` of the field, from `spatial::make_periodic_grid(shape, spacing)`: one to three axes, each with its number of points and spacing. It fixes the transform lengths and, through the spacing, the scale of the operator.

`wide`
: `false` for the compact Laplacian, `true` for the wide one.

## Returns

A `Series` of the shape of `rhs`: the solution with zero mean.

## Errors

Raises `pluss::Error` (message beginning `natsci::spectral::solve`) when `rhs` is undefined, is not real floating, has fewer axes than the grid, or its trailing axes differ from the grid shape.

## Practical Examples

### Example 1

The Poisson equation with the Laplacian of a known field as the right-hand side: the solution is that field, which has zero mean, to rounding.

<!-- example: natsci/reference/spectral/solve_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic line of n points over the length l, and a periodic plane of n0 x n1 points over l0 x l1
  const auto line = [](std::int64_t n, double l) { return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(l / static_cast<double>(n))}); };
  const auto plane = [](std::int64_t n0, std::int64_t n1, double l0, double l1) {
    return spatial::make_periodic_grid({n0, n1}, {ScalarQuantity<common::Length>::from_si(l0 / static_cast<double>(n0)), ScalarQuantity<common::Length>::from_si(l1 / static_cast<double>(n1))});
  };
  // the angle 2 pi j / n of the points of a line of n points
  const auto angle = [&](std::int64_t n) { return pluss::series::arange(0, n, 1, f64).mul(2.0 * std::numbers::pi / static_cast<double>(n)); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = line(32, 1.0);
  const auto x = angle(32);
  const auto u = x.mul(2.0).sin().add(x.mul(3.0).cos().mul(0.5));
  const auto solved = spectral::solve(spatial::laplacian(u, grid), grid, false);
  out.writeln("largest difference from the field =", flat(solved.sub(u).abs().amax())[0]);
}
```

Output

```text
largest difference from the field = 4.441e-16
```
<!-- /example -->

### Example 2

The wide stencil: the same with `wide = true` and the wide Laplacian.

<!-- example: natsci/reference/spectral/solve_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic line of n points over the length l, and a periodic plane of n0 x n1 points over l0 x l1
  const auto line = [](std::int64_t n, double l) { return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(l / static_cast<double>(n))}); };
  const auto plane = [](std::int64_t n0, std::int64_t n1, double l0, double l1) {
    return spatial::make_periodic_grid({n0, n1}, {ScalarQuantity<common::Length>::from_si(l0 / static_cast<double>(n0)), ScalarQuantity<common::Length>::from_si(l1 / static_cast<double>(n1))});
  };
  // the angle 2 pi j / n of the points of a line of n points
  const auto angle = [&](std::int64_t n) { return pluss::series::arange(0, n, 1, f64).mul(2.0 * std::numbers::pi / static_cast<double>(n)); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = line(32, 1.0);
  const auto x = angle(32);
  const auto u = x.mul(2.0).sin().add(x.mul(3.0).cos().mul(0.5));
  const auto solved = spectral::solve(spatial::wide_laplacian(u, grid), grid, true);
  out.writeln("largest difference from the field =", flat(solved.sub(u).abs().amax())[0]);
}
```

Output

```text
largest difference from the field = 6.661e-16
```
<!-- /example -->

### Example 3

A plane of 16 by 16 points: a product of a sine and a cosine, solved in two dimensions, and the residual of the equation.

<!-- example: natsci/reference/spectral/solve_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic line of n points over the length l, and a periodic plane of n0 x n1 points over l0 x l1
  const auto line = [](std::int64_t n, double l) { return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(l / static_cast<double>(n))}); };
  const auto plane = [](std::int64_t n0, std::int64_t n1, double l0, double l1) {
    return spatial::make_periodic_grid({n0, n1}, {ScalarQuantity<common::Length>::from_si(l0 / static_cast<double>(n0)), ScalarQuantity<common::Length>::from_si(l1 / static_cast<double>(n1))});
  };
  // the angle 2 pi j / n of the points of a line of n points
  const auto angle = [&](std::int64_t n) { return pluss::series::arange(0, n, 1, f64).mul(2.0 * std::numbers::pi / static_cast<double>(n)); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = plane(16, 16, 1.0, 1.0);
  const auto u = angle(16).sin().reshape({16, 1}).mul(angle(16).mul(2.0).cos().reshape({1, 16}));
  const auto rhs = spatial::laplacian(u, grid);
  const auto solved = spectral::solve(rhs, grid, false);
  out.writeln("largest difference from the field =", flat(solved.sub(u).abs().amax())[0]);
  out.writeln("largest residual of the equation =", flat(spatial::laplacian(solved, grid).sub(rhs).abs().amax())[0]);
}
```

Output

```text
largest difference from the field = 6.661e-16
largest residual of the equation = 2.842e-13
```
<!-- /example -->

### Example 4

A right-hand side with a mean, which the periodic equation cannot match: the mean is dropped, and the solution solves the equation for the rest. The solution always has zero mean.

<!-- example: natsci/reference/spectral/solve_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic line of n points over the length l, and a periodic plane of n0 x n1 points over l0 x l1
  const auto line = [](std::int64_t n, double l) { return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(l / static_cast<double>(n))}); };
  const auto plane = [](std::int64_t n0, std::int64_t n1, double l0, double l1) {
    return spatial::make_periodic_grid({n0, n1}, {ScalarQuantity<common::Length>::from_si(l0 / static_cast<double>(n0)), ScalarQuantity<common::Length>::from_si(l1 / static_cast<double>(n1))});
  };
  // the angle 2 pi j / n of the points of a line of n points
  const auto angle = [&](std::int64_t n) { return pluss::series::arange(0, n, 1, f64).mul(2.0 * std::numbers::pi / static_cast<double>(n)); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = line(32, 1.0);
  const auto x = angle(32);
  const auto rhs = x.mul(2.0).sin().add(0.5);
  const auto solved = spectral::solve(rhs, grid, false);
  const auto rest = rhs.sub(rhs.mean());
  out.writeln("mean of the right-hand side =", flat(rhs.mean())[0], " mean of the solution =", flat(solved.mean())[0]);
  out.writeln("largest residual against the right-hand side without its mean =", flat(spatial::laplacian(solved, grid).sub(rest).abs().amax())[0]);
}
```

Output

```text
mean of the right-hand side = 5.000e-01  mean of the solution = 8.470e-22
largest residual against the right-hand side without its mean = 2.331e-15
```
<!-- /example -->

### Example 5

A batch of right-hand sides: three problems with 1, 2 and 3 cycles are solved at once, and each solution is the right-hand side divided by the eigenvalue of its frequency.

<!-- example: natsci/reference/spectral/solve_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic line of n points over the length l, and a periodic plane of n0 x n1 points over l0 x l1
  const auto line = [](std::int64_t n, double l) { return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(l / static_cast<double>(n))}); };
  const auto plane = [](std::int64_t n0, std::int64_t n1, double l0, double l1) {
    return spatial::make_periodic_grid({n0, n1}, {ScalarQuantity<common::Length>::from_si(l0 / static_cast<double>(n0)), ScalarQuantity<common::Length>::from_si(l1 / static_cast<double>(n1))});
  };
  // the angle 2 pi j / n of the points of a line of n points
  const auto angle = [&](std::int64_t n) { return pluss::series::arange(0, n, 1, f64).mul(2.0 * std::numbers::pi / static_cast<double>(n)); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto grid = line(32, 1.0);
  const auto x = angle(32);
  const auto batch = x.cos().unsqueeze(0).unite(std::vector<pluss::Series>{x.mul(2.0).cos().unsqueeze(0), x.mul(3.0).cos().unsqueeze(0)}, 0);
  const auto solved = spectral::solve(batch, grid, false);
  const auto value = spectral::symbol(grid, false, f64).value;
  out.writeln("shape =", solved.sizes());
  for (std::int64_t b = 0; b < 3; ++b)
    out.writeln("problem", b, " largest difference from rhs / eigenvalue =", flat(solved.select(0, b).sub(batch.select(0, b).div(flat(value.select(0, b + 1))[0])).abs().amax())[0]);
}
```

Output

```text
shape = [3, 32]
problem 0  largest difference from rhs / eigenvalue = 1.388e-17
problem 1  largest difference from rhs / eigenvalue = 6.939e-18
problem 2  largest difference from rhs / eigenvalue = 1.041e-17
```
<!-- /example -->

### Example 6

A right-hand side that does not fit the grid, and a complex one, are refused.

<!-- example: natsci/reference/spectral/solve_6.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace spectral = pluss::subsp::natsci::common::spatial::spectral;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // a periodic line of n points over the length l, and a periodic plane of n0 x n1 points over l0 x l1
  const auto line = [](std::int64_t n, double l) { return spatial::make_periodic_grid({n}, {ScalarQuantity<common::Length>::from_si(l / static_cast<double>(n))}); };
  const auto plane = [](std::int64_t n0, std::int64_t n1, double l0, double l1) {
    return spatial::make_periodic_grid({n0, n1}, {ScalarQuantity<common::Length>::from_si(l0 / static_cast<double>(n0)), ScalarQuantity<common::Length>::from_si(l1 / static_cast<double>(n1))});
  };
  // the angle 2 pi j / n of the points of a line of n points
  const auto angle = [&](std::int64_t n) { return pluss::series::arange(0, n, 1, f64).mul(2.0 * std::numbers::pi / static_cast<double>(n)); };
  const auto grid = line(16, 1.0);
  try {
    spectral::solve(pluss::series::zeros({10}, f64), grid, false);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    spectral::solve(pluss::series::zeros({16}, pluss::ScalarType::Complex128), grid, false);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::spectral::solve: trailing spatial shape does not match the grid
natsci::spectral::solve: field must have a real floating dtype
```
<!-- /example -->

## See Also

- [`spectral::symbol`](symbol.md) gives the eigenvalues it divides by.
- [`spectral::forward`](forward.md) and [`spectral::inverse`](inverse.md) are the transforms.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="symbol.html">
    <span class="label">Previous</span>
    <span class="title">symbol</span>
  </a>
</div>
<!-- apiref:nav:end -->
