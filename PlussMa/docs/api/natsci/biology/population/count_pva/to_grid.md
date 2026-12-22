# `pva::to_grid`

[Back to Count-based viability analysis](../count_pva.md)

Place census counts taken at irregular times on a regular grid, with missing years as NaN.

## Signature

```cpp
pva::Grid pva::to_grid(
    const pluss::Series& times,
    const pluss::Series& counts,
    double dt);
```

## What It Does

[`pva::fit`](fit.md) and [`pva::loglik`](loglik.md) read a series laid out on a regular grid of step `dt`, with `NaN` where no census was taken. This function builds that layout from census times: each count goes to the grid step `round((t - t_first) / dt)`, and every step without a census is `NaN`. Use it for monitoring data with gaps.

## Parameters

`times`
: Census times in increasing order, in any unit.

`counts`
: Counts at those times, the same length.

`dt`
: Grid step in the unit of `times`, positive. Every census time must be a multiple of `dt` from the first.

## Returns

A `pva::Grid` with fields:

| Field | Type | Meaning |
|---|---|---|
| `counts` | `Series` | Counts on the grid, `NaN` for missing steps. |
| `times` | `Series` | The time of each grid step. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `times` and `counts` differ in length or are empty, when `dt` is not positive, when a census time is not a multiple of `dt` from the first, or when two censuses fall on the same step.

## Practical Examples

### Example 1

Six censuses at irregular times become a nine-step grid with three gaps.

<!-- example: natsci/reference/count_pva/to_grid_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto grid = pva::to_grid(pluss::make_series({0.0, 1.0, 2.0, 4.0, 5.0, 8.0}), pluss::make_series({120.0, 130.0, 125.0, 150.0, 160.0, 170.0}), 1.0);
  out.writeln("times  =", grid.times.items<double>());
  out.writeln("counts =", grid.counts.items<double>());
}
```

Output

```text
times  = [0, 1, 2, 3, 4, 5, 6, 7, 8]
counts = [120, 130, 125, nan, 150, 160, nan, nan, 170]
```
<!-- /example -->

### Example 2

A coarser grid: two-year steps on even years, with the observed fraction of steps.

<!-- example: natsci/reference/count_pva/to_grid_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto times = pluss::make_series({1990.0, 1992.0, 1994.0, 1998.0, 2002.0});
  const auto grid = pva::to_grid(times, pluss::make_series({50.0, 55.0, 61.0, 70.0, 88.0}), 2.0);
  out.writeln("times  =", grid.times.items<double>());
  out.writeln("counts =", grid.counts.items<double>());
  out.print_defaults(PrintOptions{}.fixed(3));
  out.writeln("observed fraction =", grid.counts.isnan().logical_not().to(pluss::ScalarType::Float64).mean().item<double>());
}
```

Output

```text
times  = [1990, 1992, 1994, 1996, 1998, 2000, 2002]
counts = [50, 55, 61, nan, 70, nan, 88]
observed fraction = 0.714
```
<!-- /example -->

### Example 3

Times that do not fit the grid and repeated steps are rejected.

<!-- example: natsci/reference/count_pva/to_grid_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto counts = pluss::make_series({10.0, 11.0, 12.0});
  try {
    pva::to_grid(pluss::make_series({0.0, 1.0, 2.5}), counts, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    pva::to_grid(pluss::make_series({0.0, 1.0, 1.0}), counts, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: count_pva::to_grid: census time is not a multiple of dt from the first census
natsci: count_pva::to_grid: two censuses fall on the same grid step
```
<!-- /example -->

## See Also

- [`pva::fit`](fit.md) and [`pva::loglik`](loglik.md) take the gridded counts.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="loglik.html">
    <span class="label">Next</span>
    <span class="title">loglik</span>
  </a>
</div>
<!-- apiref:nav:end -->
