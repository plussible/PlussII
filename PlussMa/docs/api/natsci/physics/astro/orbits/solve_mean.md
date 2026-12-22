# `astro::solve_mean`

[Back to Orbits](../orbits.md)

Kepler's equation: the eccentric or hyperbolic anomaly from the mean anomaly.

## Signature

```cpp
astro::KeplerResult astro::solve_mean(
    const pluss::Series& ecc,
    const pluss::Series& mean,
    const astro::KeplerOptions& options = {});
```

## What It Does

Solves Kepler's equation for every element of the batch at once by Newton's method. For an ellipse {math}`E - e\sin E = M`, for a hyperbola {math}`e\sinh H - H = M`. The ellipse solution is computed for the mean anomaly wrapped to `[-pi, pi]` and then restored to the turn of the input.

`astro::KeplerResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `anomaly` | `Series` | The eccentric or hyperbolic anomaly. |
| `residual` | `Series` | The residual of the equation at the solution. |
| `converged` | `Series` | 1 where the residual met the tolerance. |
| `steps` | `std::int64_t` | The Newton iterations used. |

## Parameters

`ecc`
: The eccentricity of each orbit; not negative and not 1.

`mean`
: The mean anomaly in radians, the same shape.

`opt`
: `astro::KeplerOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `max_steps` | `std::int64_t` | 64 | The most Newton iterations; raise it for eccentricities very near 1. |
| `tolerance` | `double` | 0 | The tolerance on the solution; 0 selects `1e-13` for Float64, `2e-6` for Float32. |
| `check_every` | `std::int64_t` | 4 | Iterations between convergence checks; larger means fewer checks. |
| `strict` | `bool` | `true` | When true an unconverged solve raises an error; when false the `converged` field reports it. |

## Returns

An `astro::KeplerResult`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the shapes differ, the eccentricity is negative or 1, an option is not valid, or (with `strict`) the solve does not converge.

## Practical Examples

### Example 1

`e = 0.9` and `M = 0.1`: a hard case for iteration. The residual of the equation at the solution is at rounding.

<!-- example: natsci/reference/orbits/solve_mean_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto r = astro::solve_mean(pluss::make_series({0.9}), pluss::make_series({0.1}));
  const double big_e = flat(r.anomaly)[0];
  out.writeln("E =", big_e, " E - e sin E =", big_e - 0.9 * std::sin(big_e), " target 0.1, steps =", r.steps, " converged =", flat(r.converged.to(pluss::ScalarType::Float64)));
}
```

Output

```text
E = 0.6308435276  E - e sin E = 0.1000000000  target 0.1, steps = 8  converged = [1.0000000000]
```
<!-- /example -->

### Example 2

Lanes: one call over a grid of mean anomalies from 0 to 2 pi at `e = 0.7`. The largest residual of the equation over the grid.

<!-- example: natsci/reference/orbits/solve_mean_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.sci(3));
  const auto m = pluss::series::arange(0, 13, 1, pluss::ScalarType::Float64).mul(std::numbers::pi / 6.0);
  const auto e = pluss::series::full_like(m, 0.7);
  const auto r = astro::solve_mean(e, m);
  const auto resid = r.anomaly.sub(r.anomaly.sin().mul(0.7)).sub(m).abs().amax();
  out.writeln("largest |E - e sin E - M| =", resid.item<double>(), " over", m.numel(), "angles");
}
```

Output

```text
largest |E - e sin E - M| = 4.441e-16  over 13 angles
```
<!-- /example -->

### Example 3

A hyperbola, `e = 1.5` and `M = 2`: `e sinh H - H = M`.

<!-- example: natsci/reference/orbits/solve_mean_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto r = astro::solve_mean(pluss::make_series({1.5}), pluss::make_series({2.0}));
  const double h = flat(r.anomaly)[0];
  out.writeln("H =", h, " e sinh H - H =", 1.5 * std::sinh(h) - h);
}
```

Output

```text
H = 1.61268581  e sinh H - H = 2.00000000
```
<!-- /example -->

### Example 4

Options: with `strict = false` and a single iteration allowed, an eccentric case is not solved and the result says so instead of raising an error; the default options solve it.

<!-- example: natsci/reference/orbits/solve_mean_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.sci(3));
  astro::KeplerOptions opt;
  opt.max_steps = 1;
  opt.check_every = 1;
  opt.strict = false;
  const auto bad = astro::solve_mean(pluss::make_series({0.99}), pluss::make_series({0.05}), opt);
  const auto good = astro::solve_mean(pluss::make_series({0.99}), pluss::make_series({0.05}));
  out.writeln("one step: converged =", flat(bad.converged.to(pluss::ScalarType::Float64)), " residual =", flat(bad.residual), "; default: converged =", flat(good.converged.to(pluss::ScalarType::Float64)), " residual =", flat(good.residual));
}
```

Output

```text
one step: converged = [0.000e+00]  residual = [2.864e-03] ; default: converged = [1.000e+00]  residual = [-6.939e-17]
```
<!-- /example -->

### Example 5

With the default `strict = true`, an unconverged solve raises an error; the parabolic eccentricity is rejected.

<!-- example: natsci/reference/orbits/solve_mean_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  astro::KeplerOptions opt;
  opt.max_steps = 1;
  opt.check_every = 1;
  try {
    astro::solve_mean(pluss::make_series({0.99}), pluss::make_series({0.05}), opt);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    astro::solve_mean(pluss::make_series({1.0}), pluss::make_series({0.5}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::solve_mean: Kepler solve did not converge
natsci::astro::solve_mean: parabolic anomalies require a universal variable representation
```
<!-- /example -->

## See Also

- [`astro::to_mean`](to_mean.md) and [`astro::to_true`](to_true.md) convert between the anomalies.
- [`astro::advance`](advance.md) uses it to move an orbit in time.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_true.html">
    <span class="label">Previous</span>
    <span class="title">to_true</span>
  </a>
  <a class="next-link" href="advance.html">
    <span class="label">Next</span>
    <span class="title">advance</span>
  </a>
</div>
<!-- apiref:nav:end -->
