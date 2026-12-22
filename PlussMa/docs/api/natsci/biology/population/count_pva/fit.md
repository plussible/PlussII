# `pva::fit`

[Back to Count-based viability analysis](../count_pva.md)

Fit the drift, process variance and observation variance of a census series by maximum likelihood.

## Signature

```cpp
pva::Fit pva::fit(
    const pluss::Series& counts,
    double dt = 1.0,
    std::int64_t restarts = 3);
```

## What It Does

Maximises [`pva::loglik`](loglik.md) over `(mu, ln sigma2, ln eta2)` with the Nelder-Mead minimiser, starting from the regression estimates that ignore observation error. Standard errors come from the observed information. It also returns the filtered distribution of the current log abundance, which [`pva::extinction_risk`](extinction_risk.md) uses, and the smoothed trajectory. A short or noisy series often cannot separate process variance from observation error, and the standard errors then widen or are NaN.

`pva::Parameters` with fields:

| Field | Type | Default | Meaning |
|---|---|---|---|
| `mu` | `double` | 0 | Drift of `ln N` per unit time. |
| `sigma2` | `double` | 1 | Process variance of `ln N` per unit time. |
| `eta2` | `double` | 0 | Variance of the observation error on `ln N`. |

## Parameters

`counts`
: Counts on a regular grid, positive, `NaN` for missing years; at least four finite censuses after the first.

`dt`
: Grid step, positive.

`restarts`
: Number of optimiser restarts from the best point so far, at least 1. More restarts guard against a stalled simplex.

## Returns

`pva::Fit` with fields:

| Field | Type | Meaning |
|---|---|---|
| `parameters` | `pva::Parameters` | The maximum-likelihood estimates. |
| `loglik` | `double` | Log-likelihood at the estimates. |
| `mu_se`, `sigma2_se`, `eta2_se` | `double` | Standard errors from the observed information; NaN when the information matrix is not positive definite. |
| `converged` | `bool` | True when the optimiser finished. |
| `filtered_mean`, `filtered_var` | `double` | Mean and variance of `ln N` at the last census given all data. |
| `dt` | `double` | The time step used. |
| `first` | `std::int64_t` | Index of the first census on the grid. |
| `smoothed_mean`, `smoothed_sd` | `Series` | Mean and standard deviation of `ln N` at each grid step after the first census given all data. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when a count is not positive or too few censuses are finite.

## Practical Examples

### Example 1

Forty yearly censuses with known drift 0.01, process variance 0.02 and observation variance 0.01: the estimates with their standard errors.

<!-- example: natsci/reference/count_pva/fit_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 0.01
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(0.01));
  const auto counts = truth.add(noise).exp();
  const auto f = pva::fit(counts);
  out.writeln("mu     =", f.parameters.mu, "+/-", f.mu_se, " true 0.01");
  out.writeln("sigma2 =", f.parameters.sigma2, "+/-", f.sigma2_se, " true 0.02");
  out.writeln("eta2   =", f.parameters.eta2, "+/-", f.eta2_se, " true 0.01");
  out.writeln("loglik =", f.loglik, " converged =", f.converged);
}
```

Output

```text
mu     = 0.0106 +/- 0.0178  true 0.01
sigma2 = 0.0119 +/- 0.0063  true 0.02
eta2   = 0.0129 +/- 0.0055  true 0.01
loglik = 11.3089  converged = true
```
<!-- /example -->

### Example 2

The fitted family contains the model without observation error, so its log-likelihood is at least that of the best such model, built from the mean and variance of the log changes. For a series that really has no observation error the gain is small.

<!-- example: natsci/reference/count_pva/fit_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 1e-12
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(1e-12));
  const auto counts = truth.add(noise).exp();
  const auto f = pva::fit(counts);
  // the best model without observation error: the regression estimates with variance divisor q
  const auto log_change = counts.log().diff(1);
  const double mu = log_change.mean().item<double>(), sigma2 = log_change.sub(mu).square().mean().item<double>();
  out.writeln("fit                   : mu =", f.parameters.mu, " sigma2 =", f.parameters.sigma2, " eta2 =", f.parameters.eta2, " loglik =", f.loglik);
  out.writeln("no observation error  : mu =", mu, " sigma2 =", sigma2, " eta2 = 0", " loglik =", pva::loglik(counts, {.mu = mu, .sigma2 = sigma2, .eta2 = 0.0}));
}
```

Output

```text
fit                   : mu = 0.015217  sigma2 = 0.011341  eta2 = 0.003078  loglik = 24.168658
no observation error  : mu = 0.016590  sigma2 = 0.017585  eta2 = 0  loglik = 23.455331
```
<!-- /example -->

### Example 3

Missing years and the smoothed abundance: every fifth census removed, the smoothed standard deviation widens in the gaps.

<!-- example: natsci/reference/count_pva/fit_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 0.01
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(0.01));
  const auto counts = truth.add(noise).exp();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto keep = pluss::series::arange(0.0, 40.0, 1.0, pluss::ScalarType::Float64).remainder(5.0).ne(2.0);
  const auto sparse = pluss::series::where(keep, counts, counts.mul(0.0).add(nan));
  const auto f = pva::fit(sparse);
  out.writeln("mu =", f.parameters.mu, " sigma2 =", f.parameters.sigma2, " eta2 =", f.parameters.eta2);
  out.writeln("smoothed sd at steps 0..5 after the first census =", f.smoothed_sd.slice(0, 0, 6, 1).items<double>());
  out.writeln("filtered ln N at the last census =", f.filtered_mean, " variance", f.filtered_var);
}
```

Output

```text
mu = 0.0107  sigma2 = 0.0078  eta2 = 0.0099
smoothed sd at steps 0..5 after the first census = [0.0698, 0.0829, 0.0672, 0.0641, 0.0640, 0.0670]
filtered ln N at the last census = 5.5142  variance 0.0059
```
<!-- /example -->

## See Also

- [`pva::extinction_risk`](extinction_risk.md) and [`pva::ultimate_extinction_risk`](ultimate_extinction_risk.md) use the fit.
- [`birth_death::dennis_estimate`](../birth_death/dennis_estimate.md) is the estimate without observation error.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="loglik.html">
    <span class="label">Previous</span>
    <span class="title">loglik</span>
  </a>
  <a class="next-link" href="extinction_risk.html">
    <span class="label">Next</span>
    <span class="title">extinction_risk</span>
  </a>
</div>
<!-- apiref:nav:end -->
