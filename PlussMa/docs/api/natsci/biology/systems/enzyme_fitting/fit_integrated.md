# `ef::fit_integrated`

[Back to Enzyme progress-curve fitting](../enzyme_fitting.md)

Fit Vmax and Km to progress curves with the integrated rate law.

## Signature

```cpp
ef::EnzymeFit ef::fit_integrated(
    const ef::ProgressData& d,
    const pluss::Series& guess,
    const pluss::subsp::natsci::common::estimation::Options& opt = {});
```

## What It Does

Fits one pair `(Vmax, Km)` to all progress curves together by Levenberg-Marquardt least squares. The curves follow the integrated Michaelis-Menten law, in closed form through the Lambert W function,

```{math}
S(t) = K_m\, W\!\left(\frac{S_0}{K_m} \exp\frac{S_0 - V_{\max} t}{K_m}\right),
```

which holds when the enzyme concentration is small against `S0 + Km`. Fitting whole curves, not initial rates, uses every observation. Each row of `guess` is a separate fit, all solved in one batch. Constants are reported positive, with their 95% confidence intervals from the Jacobian at the solution.

`ef::ProgressData` with fields:

| Field | Type | Meaning |
|---|---|---|
| `times` | `Series` `[M]` | The observation times, increasing, after the start. |
| `substrate` | `Series` `[K, M]` | The measured substrate concentration of each of `K` progress curves at those times. |
| `initial` | `Series` `[K]` | The starting substrate concentration of each curve. |

`ef::EnzymeFit` with fields:

| Field | Type | Meaning |
|---|---|---|
| `fit.beta` | `Series` `[L, P]` | The fitted constants of each of `L` starting guesses, in the order Vmax, Km (and Kp). Always positive. |
| `fit.sse` | `Series` `[L]` | The sum of squared residuals. |
| `fit.residuals` | `Series` `[L, K*M]` | Data minus model, curve after curve. |
| `fit.jacobian` | `Series` `[L, K*M, P]` | The sensitivity of each prediction to each constant at the fit. |
| `fit.iterations` | `Series` `[L]` | Levenberg-Marquardt iterations used. |
| `fit.converged` | `Series` `[L]` | 1 when a tolerance ended the fit; 0 when the iteration limit did, or a constant ran off to more than a million times its starting value. |
| `intervals.lower`, `intervals.upper` | `Series` `[L, P]` | The 95% confidence interval of each constant. |
| `intervals.standard_error` | `Series` `[L, P]` | Its standard error. Intervals are NaN for a constant the data cannot determine. |

## Parameters

`d`
: The progress curves.

`guess`
: Starting constants `[L, 2]`, one row per fit, none zero.

`opt`
: The optimiser options, `pluss::subsp::natsci::common::estimation::Options`:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `tol_x` | `double` | 1e-8 | Stop when the parameters change by less than this, relatively. |
| `tol_fun` | `double` | 1e-8 | Stop when the sum of squares changes by less than this, relatively. |
| `derivative_step` | `double` | 6.06e-6 | Relative step of the finite-difference Jacobian. |
| `max_iterations` | `int` | 100 | The most iterations; a fit that reaches it reports `converged = 0`. |

## Returns

`ef::EnzymeFit` with fields:

| Field | Type | Meaning |
|---|---|---|
| `fit.beta` | `Series` `[L, P]` | The fitted constants of each of `L` starting guesses, in the order Vmax, Km (and Kp). Always positive. |
| `fit.sse` | `Series` `[L]` | The sum of squared residuals. |
| `fit.residuals` | `Series` `[L, K*M]` | Data minus model, curve after curve. |
| `fit.jacobian` | `Series` `[L, K*M, P]` | The sensitivity of each prediction to each constant at the fit. |
| `fit.iterations` | `Series` `[L]` | Levenberg-Marquardt iterations used. |
| `fit.converged` | `Series` `[L]` | 1 when a tolerance ended the fit; 0 when the iteration limit did, or a constant ran off to more than a million times its starting value. |
| `intervals.lower`, `intervals.upper` | `Series` `[L, P]` | The 95% confidence interval of each constant. |
| `intervals.standard_error` | `Series` `[L, P]` | Its standard error. Intervals are NaN for a constant the data cannot determine. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the data shapes do not agree, the guess is not `[L, 2]`, or a starting value is zero or not finite.

## Practical Examples

### Example 1

Noisy curves: the fit recovers `Vmax = 2` and `Km = 5` to within the noise, and the 95% intervals contain the true values.

<!-- example: natsci/reference/enzyme_fitting/fit_integrated_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  const auto fit = ef::fit_integrated(data, ef::initial_guess(data));
  out.writeln("fitted    =", fit.fit.beta.reshape({2}).items<double>(), " true = 2 and 5");
  out.writeln("lower     =", fit.intervals.lower.reshape({2}).items<double>());
  out.writeln("upper     =", fit.intervals.upper.reshape({2}).items<double>());
  out.writeln("std error =", fit.intervals.standard_error.reshape({2}).items<double>(), " converged =", fit.fit.converged.items<double>());
}
```

Output

```text
fitted    = [1.9926, 4.9574]  true = 2 and 5
lower     = [1.9820, 4.8809]
upper     = [2.0032, 5.0339]
std error = [0.0052, 0.0378]  converged = [1.0000]
```
<!-- /example -->

### Example 2

Noiseless curves are recovered exactly, to the accuracy of the optimiser.

<!-- example: natsci/reference/enzyme_fitting/fit_integrated_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  const auto fit = ef::fit_integrated(exact, ef::initial_guess(exact));
  out.writeln("error of (Vmax, Km) =", fit.fit.beta.reshape({2}).sub(pluss::make_series({2.0, 5.0})).abs().items<double>(), " sum of squares =", fit.fit.sse.items<double>());
}
```

Output

```text
error of (Vmax, Km) = [0.00e+00, 8.88e-16]  sum of squares = [4.35e-29]
```
<!-- /example -->

### Example 3

Lanes: three starting guesses at once, shape `[3, 2]`, including a poor one. All reach the same constants.

<!-- example: natsci/reference/enzyme_fitting/fit_integrated_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  const auto guess = pluss::make_series({1.0, 3.0,   4.0, 20.0,   0.5, 1.0}).reshape({3, 2});
  const auto fit = ef::fit_integrated(data, guess);
  out.writeln("fitted Vmax =", fit.fit.beta.select(1, 0).items<double>());
  out.writeln("fitted Km   =", fit.fit.beta.select(1, 1).items<double>());
  out.writeln("converged =", fit.fit.converged.items<double>());
}
```

Output

```text
fitted Vmax = [1.99262, 1.99262, 1.99262]
fitted Km   = [4.95739, 4.95739, 4.95739]
converged = [1.00000, 1.00000, 1.00000]
```
<!-- /example -->

### Example 4

Options: allowing only two iterations stops the fit early and it reports that it did not converge, while the default converges.

<!-- example: natsci/reference/enzyme_fitting/fit_integrated_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  est::Options few;
  few.max_iterations = 2;
  const auto early = ef::fit_integrated(data, pluss::make_series({0.5, 1.0}).reshape({1, 2}), few);
  const auto full = ef::fit_integrated(data, pluss::make_series({0.5, 1.0}).reshape({1, 2}));
  out.writeln("two iterations: converged =", early.fit.converged.items<double>(), " Vmax, Km =", early.fit.beta.reshape({2}).items<double>());
  out.writeln("default:        converged =", full.fit.converged.items<double>(), " Vmax, Km =", full.fit.beta.reshape({2}).items<double>());
}
```

Output

```text
two iterations: converged = [0.0000]  Vmax, Km = [2.0092, 4.9072]
default:        converged = [1.0000]  Vmax, Km = [1.9926, 4.9574]
```
<!-- /example -->

### Example 5

A guess with the wrong shape is rejected.

<!-- example: natsci/reference/enzyme_fitting/fit_integrated_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  try {
    ef::fit_integrated(data, pluss::make_series({1.0, 3.0, 0.5}).reshape({1, 3}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: fit_integrated: the starting guess must be [fits, 2]
```
<!-- /example -->

## See Also

- [`ef::initial_guess`](initial_guess.md) gives a starting point.
- [`ef::fit_product_inhibition`](fit_product_inhibition.md) adds an inhibition constant.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="initial_guess.html">
    <span class="label">Previous</span>
    <span class="title">initial_guess</span>
  </a>
  <a class="next-link" href="fit_product_inhibition.html">
    <span class="label">Next</span>
    <span class="title">fit_product_inhibition</span>
  </a>
</div>
<!-- apiref:nav:end -->
