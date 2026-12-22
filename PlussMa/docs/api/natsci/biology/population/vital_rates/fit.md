# `vr::fit`

[Back to Vital rates to projection](../vital_rates.md)

Fit survival, growth, fecundity and recruit-size models to individual data.

## Signature

```cpp
vr::Fit vr::fit(
    const vr::Observations& data,
    bool quadratic_survival = false);
```

## What It Does

Estimates the four vital-rate functions of an integral projection model from one census interval of individual data:

- survival: logistic regression of `survived` on size (and size squared if requested);
- growth: linear regression of the next size on size over the survivors, with a Gaussian spread equal to the residual standard deviation;
- fecundity: Poisson regression (log link) of the offspring count on size;
- recruits: a Gaussian with the sample mean and standard deviation of the recruit sizes.

The result feeds [`vr::kernel`](kernel.md) and [`vr::analyze`](analyze.md). The regression results carry the usual coefficient tables, standard errors and diagnostics of the regression module.

`vr::Observations` with fields:

| Field | Type | Meaning |
|---|---|---|
| `size` | `Series` `[n]` | Size of each individual at one census. |
| `next_size` | `Series` `[n]` | Size at the next census; read only where `survived` is 1. |
| `survived` | `Series` `[n]` | 1 if the individual survived to the next census, else 0. |
| `offspring` | `Series` `[n]` | Number of offspring the individual produced (a count). |
| `recruit_size` | `Series` `[m]` | Sizes of new recruits at the next census, from any individuals. |

## Parameters

`data`
: The observations, see above. Individuals with `survived = 0` take no part in the growth regression.

`quadratic_survival`
: When true, survival is fitted on size and size squared, which allows a rise followed by a fall. The default is a straight logit in size.

## Returns

`vr::Fit` with fields:

| Field | Type | Meaning |
|---|---|---|
| `survival` | logistic regression fit | Survival probability against size (and size squared when `quadratic_survival`). |
| `growth` | linear regression fit | Next size against size over the survivors. |
| `fecundity` | Poisson regression fit | Expected offspring against size, log link. |
| `growth_sd` | `double` | Residual standard deviation of the growth regression. |
| `recruit_mean`, `recruit_sd` | `double` | Mean and standard deviation of recruit sizes. |
| `quadratic_survival` | `bool` | Whether the survival model has a squared term. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when fewer than three individuals survived, so that the growth regression has too little data, or when fewer than two recruit sizes are given.

## Practical Examples

### Example 1

Individual data simulated from known rates: the fitted coefficients against the truth (survival logit `-3 + 0.7 z`, growth `1 + 0.8 z` with spread 0.6, fecundity log-rate `-1.5 + 0.35 z`, recruits Normal(3, 0.8)).

<!-- example: natsci/reference/vital_rates/fit_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 3000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 3000;
  const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
  const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
  const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
  const auto mu = z.mul(0.35).sub(1.5).exp();
  const auto u = pluss::series::rand({n}, f64, 4);
  auto term = mu.neg().exp();
  auto cdf = term;
  auto count = u.gt(cdf).to(f64);
  for (int k = 1; k < 30; ++k) {
    term = term.mul(mu).div(static_cast<double>(k));
    cdf = cdf.add(term);
    count = count.add(u.gt(cdf).to(f64));
  }
  const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
  const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
  const auto f = vr::fit(data);
  out.writeln("survival  =", f.survival.coefficients.items<double>(), " true [-3, 0.7]");
  out.writeln("growth    =", f.growth.coefficients.items<double>(), " true [1, 0.8]");
  out.writeln("growth sd =", f.growth_sd, " true 0.6");
  out.writeln("fecundity =", f.fecundity.coefficients.items<double>(), " true [-1.5, 0.35]");
  out.writeln("recruits  =", f.recruit_mean, f.recruit_sd, " true 3, 0.8");
}
```

Output

```text
survival  = [-3.1411, 0.7260]  true [-3, 0.7]
growth    = [0.9811, 0.8030]  true [1, 0.8]
growth sd = 0.5980  true 0.6
fecundity = [-1.5155, 0.3509]  true [-1.5, 0.35]
recruits  = 3.0358 0.7651  true 3, 0.8
```
<!-- /example -->

### Example 2

A squared term for survival: the model has three coefficients, and the squared one is near zero because the data have a straight logit.

<!-- example: natsci/reference/vital_rates/fit_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 3000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 3000;
  const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
  const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
  const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
  const auto mu = z.mul(0.35).sub(1.5).exp();
  const auto u = pluss::series::rand({n}, f64, 4);
  auto term = mu.neg().exp();
  auto cdf = term;
  auto count = u.gt(cdf).to(f64);
  for (int k = 1; k < 30; ++k) {
    term = term.mul(mu).div(static_cast<double>(k));
    cdf = cdf.add(term);
    count = count.add(u.gt(cdf).to(f64));
  }
  const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
  const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
  const auto f = vr::fit(data, true);
  out.writeln("survival coefficients =", f.survival.coefficients.items<double>());
  out.writeln("standard errors       =", f.survival.std_errors.items<double>());
  out.writeln("quadratic_survival    =", f.quadratic_survival);
}
```

Output

```text
survival coefficients = [-2.5109, 0.4460, 0.0291]
standard errors       = [0.4525, 0.1916, 0.0197]
quadratic_survival    = true
```
<!-- /example -->

### Example 3

Standard errors shrink with the number of individuals: the same rates with 300 and 3000 individuals.

<!-- example: natsci/reference/vital_rates/fit_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  for (std::int64_t n : {300, 3000}) {
    // n individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
    const auto f64 = pluss::ScalarType::Float64;
      const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
    const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
    const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
    const auto mu = z.mul(0.35).sub(1.5).exp();
    const auto u = pluss::series::rand({n}, f64, 4);
    auto term = mu.neg().exp();
    auto cdf = term;
    auto count = u.gt(cdf).to(f64);
    for (int k = 1; k < 30; ++k) {
      term = term.mul(mu).div(static_cast<double>(k));
      cdf = cdf.add(term);
      count = count.add(u.gt(cdf).to(f64));
    }
    const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
    const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
    const auto f = vr::fit(data);
    out.writeln("n =", n, " growth slope =", f.growth.coefficients.items<double>()[1], "+/-", f.growth.std_errors.items<double>()[1]);
  }
}
```

Output

```text
n = 300  growth slope = 0.7963 +/- 0.0295
n = 3000  growth slope = 0.8030 +/- 0.0102
```
<!-- /example -->

### Example 4

When nobody survives the growth regression has no data, and the error names the call.

<!-- example: natsci/reference/vital_rates/fit_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // 200 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 200;
  const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
  const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
  const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
  const auto mu = z.mul(0.35).sub(1.5).exp();
  const auto u = pluss::series::rand({n}, f64, 4);
  auto term = mu.neg().exp();
  auto cdf = term;
  auto count = u.gt(cdf).to(f64);
  for (int k = 1; k < 30; ++k) {
    term = term.mul(mu).div(static_cast<double>(k));
    cdf = cdf.add(term);
    count = count.add(u.gt(cdf).to(f64));
  }
  const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
  const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
  const auto none = vr::Observations{.size = z, .next_size = next, .survived = alive.mul(0.0), .offspring = count, .recruit_size = recruits};
  try {
    vr::fit(none);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: vital_rates::fit: at least three individuals must have survived to fit growth
```
<!-- /example -->

## See Also

- [`vr::kernel`](kernel.md) and [`vr::analyze`](analyze.md) use the fit.
- [`vr::bootstrap_lambda`](bootstrap_lambda.md) refits it on resampled data.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="kernel.html">
    <span class="label">Next</span>
    <span class="title">kernel</span>
  </a>
</div>
<!-- apiref:nav:end -->
