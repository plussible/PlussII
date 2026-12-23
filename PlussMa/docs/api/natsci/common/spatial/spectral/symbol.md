# `spectral::symbol`

[Back to Spectral tools on periodic grids](../spectral.md)

The eigenvalues of the periodic Laplacian on the one-sided spectrum.

## Signature

```cpp
spectral::Symbol spectral::symbol(
    const spatial::PeriodicGrid& grid,
    bool wide,
    pluss::ScalarType dtype);
```

## What It Does

The discrete Laplacian of a periodic grid acts on each Fourier mode by a number, its eigenvalue. This returns those numbers, on the layout of [`spectral::forward`](forward.md), for the compact stencil, {math}`-(4/h^2)\sin^2(\pi j/n)` along each axis, or the wide stencil, {math}`-\sin^2(2\pi j/n)/h^2`, summed over the axes. The modes on which the operator is zero (the constant, and for the wide stencil on an even axis also the alternating mode) cannot be inverted; `keep` marks them, and `value` holds 1 there so that a division is safe.

`spectral::Symbol` with fields:

| Field | Type | Meaning |
|---|---|---|
| `value` | `pluss::Series` | The eigenvalues, of shape `[n_0, ..., n_{d-1}/2 + 1]`, with 1 on the null modes. |
| `keep` | `pluss::Series` | 1 where the mode can be inverted and 0 on the null modes, of the same shape. |

## Parameters

`grid`
: The `spatial::PeriodicGrid` of the field, from `spatial::make_periodic_grid(shape, spacing)`: one to three axes, each with its number of points and spacing. It fixes the transform lengths and, through the spacing, the scale of the operator.

`wide`
: `false` for the compact Laplacian of `spatial::laplacian`, `true` for the wide one of `spatial::wide_laplacian`.

`dtype`
: The floating type of the result, `pluss::ScalarType::Float32` or `Float64`.

## Returns

A `spectral::Symbol`.

## Errors

Raises `pluss::Error` (message beginning `natsci::spectral::symbol`) when `dtype` is not `Float32` or `Float64`.

## Practical Examples

### Example 1

The compact eigenvalues of a line of 8 points of length 1, with the null mode: the constant has no eigenvalue to invert, so `keep` is 0 there and the value is set to 1.

<!-- example: natsci/reference/spectral/symbol_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto grid = line(8, 1.0);
  const auto s = spectral::symbol(grid, false, f64);
  const auto j = pluss::series::arange(0, 5, 1, f64);
  const auto formula = j.mul(std::numbers::pi / 8.0).sin().square().mul(-4.0 * 64.0);
  out.writeln("value =", flat(s.value));
  out.writeln("keep  =", flat(s.keep));
  out.writeln("largest difference from -4 sin^2(pi j / n) / h^2 away from the null mode =", flat(s.value.sub(formula).abs().mul(s.keep).amax())[0]);
}
```

Output

```text
value = [1.00, -37.49, -128.00, -218.51, -256.00]
keep  = [0.00, 1.00, 1.00, 1.00, 1.00]
largest difference from -4 sin^2(pi j / n) / h^2 away from the null mode = 0.00
```
<!-- /example -->

### Example 2

The wide stencil on an even number of points has a second null mode, the alternating one at frequency n/2; the compact one has only the constant.

<!-- example: natsci/reference/spectral/symbol_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto grid = line(8, 1.0);
  const auto compact = spectral::symbol(grid, false, f64), wide = spectral::symbol(grid, true, f64);
  out.writeln("keep compact =", flat(compact.keep));
  out.writeln("keep wide    =", flat(wide.keep));
  out.writeln("wide value   =", flat(wide.value));
}
```

Output

```text
keep compact = [0.0, 1.0, 1.0, 1.0, 1.0]
keep wide    = [0.0, 1.0, 1.0, 1.0, 0.0]
wide value   = [1.0, -32.0, -64.0, -32.0, 1.0]
```
<!-- /example -->

### Example 3

What the eigenvalue means: the Laplacian of a cosine of three cycles is the eigenvalue of frequency 3 times the cosine.

<!-- example: natsci/reference/spectral/symbol_3.cpp -->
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
  const auto grid = line(16, 1.0);
  const auto u = angle(16).mul(3.0).cos();
  const auto s = spectral::symbol(grid, false, f64);
  const double lambda = flat(s.value.select(0, 3))[0];
  out.writeln("eigenvalue of frequency 3 =", lambda);
  out.writeln("largest difference of laplacian(u) from eigenvalue times u =", flat(spatial::laplacian(u, grid).sub(u.mul(lambda)).abs().amax())[0]);
}
```

Output

```text
eigenvalue of frequency 3 = -3.161e+02
largest difference of laplacian(u) from eigenvalue times u = 9.948e-13
```
<!-- /example -->

### Example 4

A plane of 8 by 6 points has the eigenvalues on the 8 by 4 spectrum; the eigenvalue of a mode is the sum of those of the two axes.

<!-- example: natsci/reference/spectral/symbol_4.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto grid = plane(8, 6, 1.0, 1.0);
  const auto s = spectral::symbol(grid, false, f64);
  const auto one = spectral::symbol(line(8, 1.0), false, f64).value, two = spectral::symbol(line(6, 1.0), false, f64).value;
  out.writeln("shape =", s.value.sizes());
  out.writeln("value at (2, 1) =", flat(s.value.select(0, 2).select(0, 1))[0], " sum of the axes =", flat(one.select(0, 2))[0] + flat(two.select(0, 1))[0]);
}
```

Output

```text
shape = [8, 4]
value at (2, 1) = -164.000  sum of the axes = -164.000
```
<!-- /example -->

### Example 5

Only floating-point types are accepted.

<!-- example: natsci/reference/spectral/symbol_5.cpp -->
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
  const auto grid = line(8, 1.0);
  try {
    spectral::symbol(grid, false, pluss::ScalarType::Int64);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::spectral::symbol: dtype must be Float32 or Float64
```
<!-- /example -->

## See Also

- [`spectral::solve`](solve.md) divides by it.
- [`spectral::forward`](forward.md) gives the layout it follows.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="inverse.html">
    <span class="label">Previous</span>
    <span class="title">inverse</span>
  </a>
  <a class="next-link" href="solve.html">
    <span class="label">Next</span>
    <span class="title">solve</span>
  </a>
</div>
<!-- apiref:nav:end -->
