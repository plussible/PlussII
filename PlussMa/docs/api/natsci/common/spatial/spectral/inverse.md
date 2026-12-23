# `spectral::inverse`

[Back to Spectral tools on periodic grids](../spectral.md)

The real field of a one-sided Fourier spectrum.

## Signature

```cpp
pluss::Series spectral::inverse(
    const pluss::Series& spectrum,
    const spatial::PeriodicGrid& grid);
```

## What It Does

Undoes [`spectral::forward`](forward.md): the inverse transform along the other grid axes, then the real inverse transform along the last, with the scale {math}`1/N` that makes the pair exact. The length of the last axis comes from the grid, so a spectrum of {math}`n/2 + 1` entries gives a field of `n` points whether `n` is even or odd. The result is real. Change the spectrum between the two calls to filter the field.

## Parameters

`spectrum`
: A complex `Series` whose last `grid.dim()` axes are the shape `[n_0, ..., n_{d-1}/2 + 1]`; leading axes are batches.

`grid`
: The `spatial::PeriodicGrid` of the field, from `spatial::make_periodic_grid(shape, spacing)`: one to three axes, each with its number of points and spacing. It fixes the transform lengths and, through the spacing, the scale of the operator.

## Returns

A real `Series` of shape `[..., n_0, ..., n_{d-1}]`.

## Errors

Raises `pluss::Error` (message beginning `natsci::spectral::inverse`) when the spectrum is undefined or not complex, has fewer axes than the grid, or its trailing axes differ from the one-sided shape of the grid.

## Practical Examples

### Example 1

A round trip: the field comes back to rounding.

<!-- example: natsci/reference/spectral/inverse_1.cpp -->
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
  const auto x = angle(16);
  const auto u = x.sin().add(x.mul(5.0).cos().mul(0.4)).add(0.7);
  const auto back = spectral::inverse(spectral::forward(u, grid), grid);
  out.writeln("largest difference =", flat(back.sub(u).abs().amax())[0]);
}
```

Output

```text
largest difference = 4.441e-16
```
<!-- /example -->

### Example 2

A low-pass filter: the frequencies above 2 are set to zero between the two transforms. Of a sum of a sine of one cycle and a sine of seven, only the first is left.

<!-- example: natsci/reference/spectral/inverse_2.cpp -->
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
  const auto u = x.sin().add(x.mul(7.0).sin().mul(0.3));
  const auto keep = pluss::series::arange(0, 17, 1, f64).le(2.0).to(pluss::ScalarType::Complex128);
  const auto smooth = spectral::inverse(spectral::forward(u, grid).mul(keep), grid);
  out.writeln("largest difference from the sine of one cycle =", flat(smooth.sub(x.sin()).abs().amax())[0]);
  out.writeln("largest of the removed part =", flat(u.sub(smooth).abs().amax())[0]);
}
```

Output

```text
largest difference from the sine of one cycle = 8.882e-16
largest of the removed part = 3.000e-01
```
<!-- /example -->

### Example 3

An odd number of points: 15 points have 8 frequencies, and the grid tells the inverse that the field has 15 points, not 14.

<!-- example: natsci/reference/spectral/inverse_3.cpp -->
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
  const auto grid = line(15, 1.0);
  const auto u = angle(15).mul(2.0).cos().add(angle(15).sin().mul(0.5));
  const auto spectrum = spectral::forward(u, grid);
  const auto back = spectral::inverse(spectrum, grid);
  out.writeln("spectrum shape =", spectrum.sizes(), " field shape =", back.sizes(), " largest difference =", flat(back.sub(u).abs().amax())[0]);
}
```

Output

```text
spectrum shape = [8]  field shape = [15]  largest difference = 6.661e-16
```
<!-- /example -->

### Example 4

A plane: the transform and its inverse over two axes.

<!-- example: natsci/reference/spectral/inverse_4.cpp -->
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
  const auto grid = plane(8, 6, 1.0, 1.0);
  const auto u = angle(8).reshape({8, 1}).sin().mul(angle(6).mul(2.0).reshape({1, 6}).cos());
  const auto spectrum = spectral::forward(u, grid);
  const auto back = spectral::inverse(spectrum, grid);
  out.writeln("spectrum shape =", spectrum.sizes(), " largest difference =", flat(back.sub(u).abs().amax())[0]);
}
```

Output

```text
spectrum shape = [8, 4]  largest difference = 4.441e-16
```
<!-- /example -->

### Example 5

A spectrum of the wrong length, and a real spectrum, are refused.

<!-- example: natsci/reference/spectral/inverse_5.cpp -->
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
    spectral::inverse(pluss::series::zeros({5}, pluss::ScalarType::Complex128), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    spectral::inverse(pluss::series::zeros({9}, f64), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::spectral::inverse: trailing spectrum shape does not match the grid (the last axis holds n/2 + 1 frequencies)
natsci::spectral::inverse: spectrum must have a complex dtype
```
<!-- /example -->

## See Also

- [`spectral::forward`](forward.md) is the transform.
- [`spectral::symbol`](symbol.md) gives the eigenvalues that act on the spectrum.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="forward.html">
    <span class="label">Previous</span>
    <span class="title">forward</span>
  </a>
  <a class="next-link" href="symbol.html">
    <span class="label">Next</span>
    <span class="title">symbol</span>
  </a>
</div>
<!-- apiref:nav:end -->
