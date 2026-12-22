# `pva::loglik`

[Back to Count-based viability analysis](../count_pva.md)

The exact log-likelihood of a census series under the diffusion model with observation error.

## Signature

```cpp
double pva::loglik(
    const pluss::Series& counts,
    const pva::Parameters& q,
    double dt = 1.0);
```

## What It Does

Treats `ln N` as Brownian motion with drift `mu` and variance `sigma2` per unit time, observed with Gaussian error of variance `eta2`. It is a linear-Gaussian state-space model, so the log-likelihood of the later censuses given the first comes exactly from a Kalman filter that skips missing years. With `eta2 = 0` it reduces to the sum of normal log densities of the log changes.

`pva::Parameters` with fields:

| Field | Type | Default | Meaning |
|---|---|---|---|
| `mu` | `double` | 0 | Drift of `ln N` per unit time. |
| `sigma2` | `double` | 1 | Process variance of `ln N` per unit time. |
| `eta2` | `double` | 0 | Variance of the observation error on `ln N`. |

## Parameters

`counts`
: Counts on a regular grid, positive, `NaN` for missing years; at least four censuses are needed.

`q`
: The parameters, see above.

`dt`
: Grid step. A longer step multiplies the variance and the drift per step.

## Returns

The log-likelihood as a `double`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when a count is not positive, or when fewer than four censuses are finite.

## Practical Examples

### Example 1

Without observation error the likelihood is a sum of normal log densities of the log changes, and the filter gives it exactly.

<!-- example: natsci/reference/count_pva/loglik_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto counts = pluss::make_series({100.0, 104.0, 99.0, 108.0, 115.0, 111.0, 120.0, 128.0});
  const double mu = 0.04, sigma2 = 0.01;
  const auto change = counts.log().diff(1);
  const auto direct = change.sub(mu).square().div(2.0 * sigma2).add(0.5 * std::log(2.0 * std::numbers::pi * sigma2)).sum().neg();
  out.writeln("filter =", pva::loglik(counts, {.mu = mu, .sigma2 = sigma2, .eta2 = 0.0}));
  out.writeln("direct =", direct.item<double>());
}
```

Output

```text
filter = 8.76409860
direct = 8.76409860
```
<!-- /example -->

### Example 2

The likelihood as a function of the drift peaks near the average log change: here the maximum over a grid of drifts.

<!-- example: natsci/reference/count_pva/loglik_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto counts = pluss::make_series({100.0, 104.0, 99.0, 108.0, 115.0, 111.0, 120.0, 128.0});
  const auto drifts = pluss::series::linspace(-0.02, 0.12, 8, pluss::ScalarType::Float64).items<double>();
  for (double mu : drifts)
    out.writeln("mu =", mu, " loglik =", pva::loglik(counts, {.mu = mu, .sigma2 = 0.01, .eta2 = 0.0}));
  out.writeln("mean log change =", counts.log().diff(1).mean().item<double>());
}
```

Output

```text
mu = -0.0200  loglik = 7.7029
mu = -0.0000  loglik = 8.3367
mu = 0.0200  loglik = 8.6904
mu = 0.0400  loglik = 8.7641
mu = 0.0600  loglik = 8.5578
mu = 0.0800  loglik = 8.0715
mu = 0.1000  loglik = 7.3053
mu = 0.1200  loglik = 6.2590
mean log change = 0.0353
```
<!-- /example -->

### Example 3

Observation error and missing years: the same data with two years missing, and a positive observation variance.

<!-- example: natsci/reference/count_pva/loglik_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto full = pluss::make_series({100.0, 104.0, 99.0, 108.0, 115.0, 111.0, 120.0, 128.0});
  const auto gaps = pluss::make_series({100.0, 104.0, nan, 108.0, 115.0, nan, 120.0, 128.0});
  out.writeln("all censuses     =", pva::loglik(full, {.mu = 0.04, .sigma2 = 0.005, .eta2 = 0.005}));
  out.writeln("two years missing =", pva::loglik(gaps, {.mu = 0.04, .sigma2 = 0.005, .eta2 = 0.005}));
  try {
    pva::loglik(pluss::make_series({100.0, 104.0, -1.0, 108.0, 115.0}), {});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
all censuses     = 8.1267
two years missing = 5.7111
natsci: count_pva: counts must be positive (NaN marks a missing census)
```
<!-- /example -->

## See Also

- [`pva::fit`](fit.md) maximises it.
- [`pva::to_grid`](to_grid.md) prepares the counts.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_grid.html">
    <span class="label">Previous</span>
    <span class="title">to_grid</span>
  </a>
  <a class="next-link" href="fit.html">
    <span class="label">Next</span>
    <span class="title">fit</span>
  </a>
</div>
<!-- apiref:nav:end -->
