# `bd::dennis_estimate`

[Back to Birth-death populations](../birth_death.md)

Estimate the drift and variance of a log population from a census series.

## Signature

```cpp
bd::DiffusionEstimate bd::dennis_estimate(
    const pluss::Series& counts,
    const pluss::Series& times);
```

## What It Does

Fits the diffusion model of `ln N` to counts taken at possibly unequal intervals by the regression of Dennis, Munholland and Scott: with `tau_i` the interval and `y_i = ln(N_{i+1} / N_i) / sqrt(tau_i)`, the drift `mu` is the slope of `y` on `sqrt(tau_i)` through the origin, and the variance `sigma^2` is the residual variance of that regression. The result feeds [`bd::quasi_extinction_cdf`](quasi_extinction_cdf.md).

## Parameters

`counts`
: Census counts `[..., q + 1]`, positive. Several series can be fitted at once along leading axes.

`times`
: Census times `[q + 1]` or `[..., q + 1]`, increasing, in the units of the rates wanted.

## Returns

A `bd::DiffusionEstimate` with fields:

| Field | Type | Meaning |
|---|---|---|
| `mu` | `Series` | Estimated drift of `ln N` per unit time. |
| `sigma2` | `Series` | Estimated variance per unit time. |
| `mu_standard_error` | `Series` | Standard error of `mu`. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when there are fewer than three censuses or `times` does not match `counts`.

## Practical Examples

### Example 1

Exact exponential growth has no scatter: `ln N` rises linearly, so the drift is recovered exactly and the variance is zero.

<!-- example: natsci/reference/birth_death/dennis_estimate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto times = pluss::series::arange(0.0, 8.0, 1.0, pluss::ScalarType::Float64);
  const auto counts = times.mul(0.1).exp().mul(100.0);
  const auto e = bd::dennis_estimate(counts, times);
  out.writeln("mu =", e.mu.item<double>(), " sigma2 =", e.sigma2.item<double>());
}
```

Output

```text
mu = 0.10000000  sigma2 = 0.00000000
```
<!-- /example -->

### Example 2

Recovering known parameters: 20000 simulated census series of 10 yearly counts with drift 0.08 and variance 0.04 give estimates whose mean is close to the truth.

<!-- example: natsci/reference/birth_death/dennis_estimate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
  const auto drift = [](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(0.08); };
  const auto diffusion = [](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(0.2); };
  const auto x0 = pluss::series::full({20000}, std::log(100.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(drift, diffusion, x0, 10.0, 10, 4, 5);
  const auto counts = path.x.exp().transpose(0, 1);
  const auto e = bd::dennis_estimate(counts, pluss::series::arange(0.0, 11.0, 1.0, pluss::ScalarType::Float64));
  out.writeln("mean mu     =", e.mu.mean().item<double>(), " true 0.08");
  out.writeln("mean sigma2 =", e.sigma2.mean().item<double>(), " true 0.04");
  out.writeln("typical standard error of mu =", e.mu_standard_error.mean().item<double>());
}
```

Output

```text
mean mu     = 0.0803  true 0.08
mean sigma2 = 0.0400  true 0.04
typical standard error of mu = 0.0615
```
<!-- /example -->

### Example 3

Unequal census intervals are handled by the times; fewer than three censuses are rejected.

<!-- example: natsci/reference/birth_death/dennis_estimate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto times = pluss::make_series({0.0, 1.0, 3.0, 4.0, 7.0, 8.0});
  const auto counts = pluss::make_series({100.0, 108.0, 123.0, 131.0, 160.0, 171.0});
  const auto e = bd::dennis_estimate(counts, times);
  out.writeln("mu =", e.mu.item<double>(), " sigma2 =", e.sigma2.item<double>(), " se(mu) =", e.mu_standard_error.item<double>());
  try {
    bd::dennis_estimate(counts.slice(0, 0, 2, 1), times.slice(0, 0, 2, 1));
  } catch (const pluss::Error &err) {
    out.writeln(err.message());
  }
}
```

Output

```text
mu = 0.067062  sigma2 = 0.000031  se(mu) = 0.001964
natsci: dennis_estimate: need at least three censuses and matching times
```
<!-- /example -->

## See Also

- [`bd::quasi_extinction_cdf`](quasi_extinction_cdf.md) turns the estimates into a risk.
- [`stochastic_growth::simulate`](../stochastic_growth/simulate.md) generates test series.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="quasi_extinction_cdf.html">
    <span class="label">Previous</span>
    <span class="title">quasi_extinction_cdf</span>
  </a>
</div>
<!-- apiref:nav:end -->
