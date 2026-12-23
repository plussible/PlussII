# `spectral::forward`

[Back to Spectral tools on periodic grids](../spectral.md)

The Fourier transform of a real field on a periodic grid.

## Signature

```cpp
pluss::Series spectral::forward(
    const pluss::Series& field,
    const spatial::PeriodicGrid& grid);
```

## What It Does

Transforms a real field to its one-sided Fourier spectrum: a real transform along the last grid axis, which keeps the {math}`n/2 + 1` frequencies that are not the conjugates of others, and a complex transform along the other grid axes. The transform is not scaled: the entry of frequency {math}`k` is {math}`\sum_j u_j e^{-2\pi i jk/n}` along each axis, so the entry of frequency zero is the sum of the field and a cosine of amplitude one with whole cycles has the magnitude {math}`n/2` at its frequency. Leading axes in front of the grid axes are batch axes and pass through. [`spectral::inverse`](inverse.md) undoes it.

## Parameters

`field`
: A real floating-point `Series` whose last `grid.dim()` axes are the grid shape. Any leading axes are batches, transformed independently.

`grid`
: The `spatial::PeriodicGrid` of the field, from `spatial::make_periodic_grid(shape, spacing)`: one to three axes, each with its number of points and spacing. It fixes the transform lengths and, through the spacing, the scale of the operator.

## Returns

A complex `Series` of shape `[..., n_0, ..., n_{d-1}/2 + 1]`: the leading axes of the field, then the grid shape with the last axis cut to {math}`n/2 + 1`.

## Errors

Raises `pluss::Error` (message beginning `natsci::spectral::forward`) when the field is undefined, is not real floating, has fewer axes than the grid, or its trailing axes differ from the grid shape.

## Practical Examples

### Example 1

A cosine of three whole cycles on 16 points: its spectrum has the magnitude {math}`n/2 = 8` at frequency 3 and nothing elsewhere. The spectrum has 9 entries.

<!-- example: natsci/reference/spectral/forward_1.cpp -->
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
  const auto grid = line(16, 1.0);
  const auto u = angle(16).mul(3.0).cos();
  const auto spectrum = spectral::forward(u, grid);
  out.writeln("shape =", spectrum.sizes());
  out.writeln("magnitudes =", flat(spectrum.abs()));
}
```

Output

```text
shape = [9]
magnitudes = [0.000, 0.000, 0.000, 8.000, 0.000, 0.000, 0.000, 0.000, 0.000]
```
<!-- /example -->

### Example 2

The frequency zero holds the sum of the field. A constant 1.5 plus a sine of two cycles has the sum 24 and the magnitude 8 at frequency 2.

<!-- example: natsci/reference/spectral/forward_2.cpp -->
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
  const auto grid = line(16, 1.0);
  const auto u = angle(16).mul(2.0).sin().add(1.5);
  const auto spectrum = spectral::forward(u, grid).abs();
  out.writeln("frequency 0 =", flat(spectrum.select(0, 0))[0], " sum of the field =", flat(u.sum())[0]);
  out.writeln("frequency 2 =", flat(spectrum.select(0, 2))[0]);
  out.writeln("largest of the other frequencies =", flat(spectrum.select(0, 1).maximum(spectrum.select(0, 3)).maximum(spectrum.select(0, 4)))[0]);
}
```

Output

```text
frequency 0 = 24.000  sum of the field = 24.000
frequency 2 = 8.000
largest of the other frequencies = 0.000
```
<!-- /example -->

### Example 3

A plane wave on a plane of 8 by 6 points, with two cycles along the first axis and one along the second: the spectrum is 8 by 4, with the magnitude {math}`n_0 n_1/2 = 24` at the frequencies (2, 1).

<!-- example: natsci/reference/spectral/forward_3.cpp -->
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
  const auto a = angle(8).mul(2.0).reshape({8, 1});
  const auto b = angle(6).reshape({1, 6});
  const auto spectrum = spectral::forward(a.add(b).cos(), grid).abs();
  out.writeln("shape =", spectrum.sizes());
  out.writeln("at (2, 1) =", flat(spectrum.select(0, 2).select(0, 1))[0], " at (6, 1) =", flat(spectrum.select(0, 6).select(0, 1))[0], " largest =", flat(spectrum.amax())[0]);
}
```

Output

```text
shape = [8, 4]
at (2, 1) = 24.000  at (6, 1) = 0.000  largest = 24.000
```
<!-- /example -->

### Example 4

A batch: three fields with 1, 2 and 3 cycles are transformed together, and each has its peak at its own frequency.

<!-- example: natsci/reference/spectral/forward_4.cpp -->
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
  const auto grid = line(16, 1.0);
  const auto x = angle(16);
  const auto batch = x.cos().unsqueeze(0).unite(std::vector<pluss::Series>{x.mul(2.0).cos().unsqueeze(0), x.mul(3.0).cos().unsqueeze(0)}, 0);
  const auto spectrum = spectral::forward(batch, grid).abs();
  out.writeln("shape =", spectrum.sizes());
  for (std::int64_t b = 0; b < 3; ++b)
    out.writeln("field", b, " magnitude at frequency", b + 1, "=", flat(spectrum.select(0, b).select(0, b + 1))[0]);
}
```

Output

```text
shape = [3, 9]
field 0  magnitude at frequency 1 = 8.000
field 1  magnitude at frequency 2 = 8.000
field 2  magnitude at frequency 3 = 8.000
```
<!-- /example -->

### Example 5

A field whose length is not the grid length is refused.

<!-- example: natsci/reference/spectral/forward_5.cpp -->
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
    spectral::forward(pluss::series::zeros({10}, f64), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    spectral::forward(pluss::series::zeros({16}, pluss::ScalarType::Int64), grid);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::spectral::forward: trailing spatial shape does not match the grid
natsci::spectral::forward: field must have a floating or complex dtype
```
<!-- /example -->

## See Also

- [`spectral::inverse`](inverse.md) is the inverse transform.
- [`spectral::solve`](solve.md) uses it to solve a Poisson equation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="inverse.html">
    <span class="label">Next</span>
    <span class="title">inverse</span>
  </a>
</div>
<!-- apiref:nav:end -->
