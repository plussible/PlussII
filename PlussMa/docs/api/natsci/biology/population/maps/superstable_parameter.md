# `maps::superstable_parameter`

[Back to Population maps](../maps.md)

Find the parameter at which a map has a superstable cycle of a given period.

## Signature

```cpp
pluss::Series maps::superstable_parameter(
    const std::function<pluss::Series(const pluss::Series&, const pluss::Series&)>& map,
    double critical_point,
    std::int64_t period,
    const pluss::Series& r_guess,
    double tolerance = 1e-14,
    std::int64_t max_iterations = 100);
```

## What It Does

A cycle is superstable when it passes through the critical point `c` of the map, where the slope is zero, so its multiplier is 0. This function solves `f_r^p(c) = c` for the parameter `r` by a secant iteration, one lane per guess. The superstable parameters of period 1, 2, 4, 8, ... converge geometrically to the onset of chaos, and the ratio of successive gaps tends to the Feigenbaum constant 4.669.

## Parameters

`map`
: The map as a callable `(x, r)` returning a `Series`, such as `[](const pluss::Series& x, const pluss::Series& r) { return maps::logistic(x, r); }`.

`critical_point`
: The point `c` where `f'(c) = 0`; `0.5` for the logistic map.

`period`
: Cycle length `p`, a positive integer.

`r_guess`
: Starting parameters, any shape; each lane converges to the nearest solution. A guess far from the target can land on a different period.

`tolerance`
: Stop when the largest `|f_r^p(c) - c|` falls below it.

`max_iterations`
: Secant iterations allowed; the last iterate is returned if the tolerance is not met.

## Returns

A `Series` shaped like `r_guess` holding the parameters.

## Errors

None are raised. A guess that does not lead to a solution returns the last iterate, so check the result with [`maps::periodic_point`](periodic_point.md).

## Practical Examples

### Example 1

The first three superstable parameters of the logistic map: `r = 2`, `1 + sqrt(5)` and 3.4985616993.

<!-- example: natsci/reference/maps/superstable_parameter_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto map = [](const pluss::Series &x, const pluss::Series &r) { return maps::logistic(x, r); };
  const auto guess = pluss::make_series({1.9, 3.2, 3.5});
  out.writeln("period 1 =", maps::superstable_parameter(map, 0.5, 1, guess.slice(0, 0, 1, 1)).items<double>(), " exact 2");
  out.writeln("period 2 =", maps::superstable_parameter(map, 0.5, 2, guess.slice(0, 1, 2, 1)).items<double>(), " exact", 1.0 + std::sqrt(5.0));
  out.writeln("period 4 =", maps::superstable_parameter(map, 0.5, 4, guess.slice(0, 2, 3, 1)).items<double>());
}
```

Output

```text
period 1 = [2.0000000000]  exact 2
period 2 = [3.2360679775]  exact 3.2360679775
period 4 = [3.4985616993]
```
<!-- /example -->

### Example 2

The cascade: each guess extrapolates the previous gaps by the Feigenbaum ratio, and the ratio of successive gaps approaches 4.669.

<!-- example: natsci/reference/maps/superstable_parameter_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto map = [](const pluss::Series &x, const pluss::Series &r) { return maps::logistic(x, r); };
  std::vector<double> r = {2.0, maps::superstable_parameter(map, 0.5, 2, pluss::make_series({3.2})).items<double>()[0]};
  for (int n = 2; n <= 6; ++n) {
    const double guess = r[n - 1] + (r[n - 1] - r[n - 2]) / 4.669;
    r.push_back(maps::superstable_parameter(map, 0.5, std::int64_t{1} << n, pluss::make_series({guess})).items<double>()[0]);
  }
  const auto rs = pluss::make_series(r);
  const auto gaps = rs.slice(0, 1, 7, 1).sub(rs.slice(0, 0, 6, 1));
  out.writeln("R_n    =", rs.items<double>());
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("ratios =", gaps.slice(0, 0, 5, 1).div(gaps.slice(0, 1, 6, 1)).items<double>());
}
```

Output

```text
R_n    = [2.0000000000, 3.2360679775, 3.4985616993, 3.5546408628, 3.5666673799, 3.5692435316, 3.5697952937]
ratios = [4.708943, 4.680771, 4.662960, 4.668404, 4.668954]
```
<!-- /example -->

### Example 3

A cycle of period 3 sits in the chaotic window: its superstable parameter is 3.8318740552, and the cycle multiplier there is 0.

<!-- example: natsci/reference/maps/superstable_parameter_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto map = [](const pluss::Series &x, const pluss::Series &r) { return maps::logistic(x, r); };
  const auto r = maps::superstable_parameter(map, 0.5, 3, pluss::make_series({3.83}));
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto df = [&](const pluss::Series &x) { return maps::logistic_derivative(x, r); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.5}), 3);
  out.writeln("r          =", r.items<double>());
  out.print_defaults(PrintOptions{}.sci(2));
  out.writeln("multiplier =", c.multiplier.items<double>());
}
```

Output

```text
r          = [3.8318740553]
multiplier = [-2.37e-14]
```
<!-- /example -->

## See Also

- [`maps::periodic_point`](periodic_point.md) confirms the multiplier is 0 at the result.
- [`maps::lyapunov`](lyapunov.md) shows the exponent dipping towards minus infinity at these parameters.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="periodic_point.html">
    <span class="label">Previous</span>
    <span class="title">periodic_point</span>
  </a>
</div>
<!-- apiref:nav:end -->
