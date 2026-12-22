# `vr::bootstrap_lambda`

[Back to Vital rates to projection](../vital_rates.md)

The sampling uncertainty of the growth rate by case-resampling bootstrap.

## Signature

```cpp
vr::Bootstrap vr::bootstrap_lambda(
    const vr::Observations& data,
    const ipm::Mesh& mesh,
    const pluss::Series& individual_rows,
    const pluss::Series& recruit_rows,
    bool quadratic_survival = false,
    double alpha = 0.05);
```

## What It Does

For each row of the index matrices, resamples the individuals and the recruits, refits every vital-rate regression, rebuilds the kernel and records the growth rate. The spread of those rates estimates how uncertain the growth rate is because the data are a finite sample. The matrices come from [`vr::resample`](resample.md) or are supplied, so a result can be reproduced exactly.

## Parameters

`data`
: The observations, see [`vr::fit`](fit.md).

`mesh`
: The mesh for the kernel.

`individual_rows`
: Indices `[replicates, n]` into the individuals; `n` should equal their number.

`recruit_rows`
: Indices `[replicates, m]` into the recruit sizes; the same number of rows.

`quadratic_survival`
: As in [`vr::fit`](fit.md).

`alpha`
: Total tail probability of the percentile interval; 0.05 gives a 95% interval. Raising it narrows the interval.

## Returns

`vr::Bootstrap` with fields:

| Field | Type | Meaning |
|---|---|---|
| `lambda` | `Series` `[replicates]` | The growth rate of each replicate. |
| `mean` | `double` | Mean of the replicate growth rates. |
| `standard_error` | `double` | Standard deviation of the replicate growth rates. |
| `lower`, `upper` | `double` | The percentile interval at level `alpha`. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the index matrices are not rank 2 or have different numbers of rows.

## Practical Examples

### Example 1

A 95% interval for the growth rate from 60 replicates, with the point estimate for comparison.

<!-- example: natsci/reference/vital_rates/bootstrap_lambda_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 1000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 1000;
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
  const auto mesh = ipm::mesh(-2.0, 14.0, 100);
  const auto boot = vr::bootstrap_lambda(data, mesh, vr::resample(60, n, 21), vr::resample(60, 600, 22));
  out.writeln("point estimate =", vr::analyze(vr::fit(data), mesh).lambda.item<double>());
  out.writeln("bootstrap mean =", boot.mean, " standard error =", boot.standard_error);
  out.writeln("95% interval   =", boot.lower, "to", boot.upper);
}
```

Output

```text
point estimate = 1.1313
bootstrap mean = 1.1332  standard error = 0.0365
95% interval   = 1.0558 to 1.1883
```
<!-- /example -->

### Example 2

Reproducing a result exactly: index matrices that list every individual once give replicates identical to the fit, so every replicate has the point estimate and the standard error is zero.

<!-- example: natsci/reference/vital_rates/bootstrap_lambda_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 1000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 1000;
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
  const auto mesh = ipm::mesh(-2.0, 14.0, 100);
  const auto each = pluss::series::arange(0.0, 1.0 * n, 1.0, pluss::ScalarType::Float64).unsqueeze(0).expand({5, n});
  const auto each_recruit = pluss::series::arange(0.0, 600.0, 1.0, pluss::ScalarType::Float64).unsqueeze(0).expand({5, 600});
  const auto boot = vr::bootstrap_lambda(data, mesh, each, each_recruit);
  out.writeln("point estimate =", vr::analyze(vr::fit(data), mesh).lambda.item<double>());
  out.writeln("replicates     =", boot.lambda.items<double>());
  out.writeln("standard error =", boot.standard_error);
}
```

Output

```text
point estimate = 1.1313
replicates     = [1.1313, 1.1313, 1.1313, 1.1313, 1.1313]
standard error = 0.0000
```
<!-- /example -->

### Example 3

The level `alpha`: a 50% interval is narrower than a 95% interval from the same replicates. Mismatched matrices are rejected.

<!-- example: natsci/reference/vital_rates/bootstrap_lambda_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 1000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 1000;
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
  const auto mesh = ipm::mesh(-2.0, 14.0, 100);
  const auto rows = vr::resample(60, n, 31), recruit_rows = vr::resample(60, 600, 32);
  for (double alpha : {0.05, 0.5}) {
    const auto boot = vr::bootstrap_lambda(data, mesh, rows, recruit_rows, false, alpha);
    out.writeln("alpha =", alpha, " interval =", boot.lower, "to", boot.upper);
  }
  try {
    vr::bootstrap_lambda(data, mesh, rows, vr::resample(10, 600, 33));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
alpha = 0.0500  interval = 1.0629 to 1.1830
alpha = 0.5000  interval = 1.1095 to 1.1530
natsci: bootstrap_lambda: index matrices must be [replicates, n] and [replicates, m]
```
<!-- /example -->

## See Also

- [`vr::resample`](resample.md) draws the matrices.
- [`vr::analyze`](analyze.md) gives the point estimate.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="resample.html">
    <span class="label">Previous</span>
    <span class="title">resample</span>
  </a>
</div>
<!-- apiref:nav:end -->
