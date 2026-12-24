# `ef::fit_product_inhibition`

[Back to Enzyme progress-curve fitting](../enzyme_fitting.md)

Fit Vmax, Km and a product-inhibition constant to progress curves.

## Signature

```cpp
ef::EnzymeFit ef::fit_product_inhibition(
    const ef::ProgressData& d,
    const pluss::Series& guess,
    std::int64_t steps_per_interval = 40,
    const pluss::subsp::natsci::common::estimation::Options& opt = {});
```

## What It Does

When the product of the reaction competes with the substrate for the enzyme, the rate falls as product builds up:

```{math}
\frac{dS}{dt} = -\frac{V_{\max} S}{K_m \left(1 + (S_0 - S)/K_p\right) + S}.
```

There is no closed form, so each trial set of constants integrates the curves by fourth-order Runge-Kutta, `steps_per_interval` steps between consecutive observation times, and the optimiser fits `(Vmax, Km, Kp)` to all curves together. A small `Kp` means strong inhibition; for large `Kp` the model reduces to the uninhibited one, and `Kp` cannot be determined from the data. A constant that runs away in that case, to more than a million times its starting value, is reported as not converged and its interval is NaN.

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
: Starting constants `[L, 3]` (Vmax, Km, Kp), one row per fit, none zero.

`steps_per_interval`
: Runge-Kutta steps between observation times; more steps give a smaller integration error and a slower fit.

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

Raises `pluss::Error` (message beginning `natsci:`) when the data shapes do not agree, the guess is not `[L, 3]`, or a starting value is zero or not finite.

## Practical Examples

### Example 1

Curves from an enzyme with `Vmax = 2`, `Km = 5` and strong inhibition `Kp = 3`: the fit recovers all three constants.

<!-- example: natsci/reference/enzyme_fitting/fit_product_inhibition_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <pluss/tils/kit/parallel.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // substrate curves of an enzyme with Vmax = 2, Km = 5 and a product-inhibition constant Kp = 3, integrated from each starting concentration
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 9, 1, pluss::ScalarType::Float64).mul(0.75);
  const auto rate = [&](const pluss::Series &s) { return s.mul(2.0).div(s.mul(-1.0).add(initial).div(3.0).add(1.0).mul(5.0).add(s)).neg(); };
  // each end time is an independent run, so they go in parallel
  const auto runs = parfor(times, [&](double t) { return pluss::subsp::natsci::common::dynamics::simulate(rate, initial, 0.0, t, 400); });
  const ef::ProgressData data{.times = times, .substrate = runs.transpose(0, 1), .initial = initial};
  const auto fit = ef::fit_product_inhibition(data, ef::initial_guess(data, true));
  out.writeln("fitted (Vmax, Km, Kp) =", fit.fit.beta.reshape({3}), " true = 2, 5 and 3");
  out.print_defaults(PrintOptions{}.sci(2));
  out.writeln("converged =", fit.fit.converged, " sum of squares =", fit.fit.sse);
}
```

Output

```text
fitted (Vmax, Km, Kp) = [2.0000, 5.0000, 3.0000]  true = 2, 5 and 3
converged = [1.00e+00]  sum of squares = [3.19e-23]
```
<!-- /example -->

### Example 2

Model choice: on the same inhibited curves, the uninhibited law leaves a much larger sum of squares than the inhibited one.

<!-- example: natsci/reference/enzyme_fitting/fit_product_inhibition_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <pluss/tils/kit/parallel.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // substrate curves of an enzyme with Vmax = 2, Km = 5 and a product-inhibition constant Kp = 3, integrated from each starting concentration
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 9, 1, pluss::ScalarType::Float64).mul(0.75);
  const auto rate = [&](const pluss::Series &s) { return s.mul(2.0).div(s.mul(-1.0).add(initial).div(3.0).add(1.0).mul(5.0).add(s)).neg(); };
  // each end time is an independent run, so they go in parallel
  const auto runs = parfor(times, [&](double t) { return pluss::subsp::natsci::common::dynamics::simulate(rate, initial, 0.0, t, 400); });
  const ef::ProgressData data{.times = times, .substrate = runs.transpose(0, 1), .initial = initial};
  const auto plain = ef::fit_integrated(data, ef::initial_guess(data));
  const auto inhibited = ef::fit_product_inhibition(data, ef::initial_guess(data, true));
  out.writeln("sum of squares without inhibition =", plain.fit.sse, " with =", inhibited.fit.sse);
}
```

Output

```text
sum of squares without inhibition = [9.01e-01]  with = [3.19e-23]
```
<!-- /example -->

### Example 3

Lanes: two starting guesses at once, `[2, 3]`, reach the same constants.

<!-- example: natsci/reference/enzyme_fitting/fit_product_inhibition_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <pluss/tils/kit/parallel.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // substrate curves of an enzyme with Vmax = 2, Km = 5 and a product-inhibition constant Kp = 3, integrated from each starting concentration
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 9, 1, pluss::ScalarType::Float64).mul(0.75);
  const auto rate = [&](const pluss::Series &s) { return s.mul(2.0).div(s.mul(-1.0).add(initial).div(3.0).add(1.0).mul(5.0).add(s)).neg(); };
  // each end time is an independent run, so they go in parallel
  const auto runs = parfor(times, [&](double t) { return pluss::subsp::natsci::common::dynamics::simulate(rate, initial, 0.0, t, 400); });
  const ef::ProgressData data{.times = times, .substrate = runs.transpose(0, 1), .initial = initial};
  const auto guess = pluss::make_series({1.0, 3.0, 2.0,   3.0, 8.0, 6.0}).reshape({2, 3});
  const auto fit = ef::fit_product_inhibition(data, guess);
  out.writeln("fitted Vmax =", fit.fit.beta.select(1, 0));
  out.writeln("fitted Km   =", fit.fit.beta.select(1, 1));
  out.writeln("fitted Kp   =", fit.fit.beta.select(1, 2));
}
```

Output

```text
fitted Vmax = [2.0000, 2.0000]
fitted Km   = [5.0000, 5.0000]
fitted Kp   = [3.0000, 3.0000]
```
<!-- /example -->

### Example 4

Steps between observations: fewer Runge-Kutta steps give a slightly different answer, because the curves are integrated less accurately. The fit with 5 steps against 40 steps.

<!-- example: natsci/reference/enzyme_fitting/fit_product_inhibition_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <pluss/tils/kit/parallel.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // substrate curves of an enzyme with Vmax = 2, Km = 5 and a product-inhibition constant Kp = 3, integrated from each starting concentration
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 9, 1, pluss::ScalarType::Float64).mul(0.75);
  const auto rate = [&](const pluss::Series &s) { return s.mul(2.0).div(s.mul(-1.0).add(initial).div(3.0).add(1.0).mul(5.0).add(s)).neg(); };
  // each end time is an independent run, so they go in parallel
  const auto runs = parfor(times, [&](double t) { return pluss::subsp::natsci::common::dynamics::simulate(rate, initial, 0.0, t, 400); });
  const ef::ProgressData data{.times = times, .substrate = runs.transpose(0, 1), .initial = initial};
  const auto coarse = ef::fit_product_inhibition(data, ef::initial_guess(data, true), 5);
  const auto fine = ef::fit_product_inhibition(data, ef::initial_guess(data, true), 40);
  const auto truth = pluss::make_series({2.0, 5.0, 3.0});
  out.writeln("error of the constants, 5 steps  =", coarse.fit.beta.reshape({3}).sub(truth).abs());
  out.writeln("error of the constants, 40 steps =", fine.fit.beta.reshape({3}).sub(truth).abs());
}
```

Output

```text
error of the constants, 5 steps  = [8.15e-09, 1.35e-07, 1.07e-07]
error of the constants, 40 steps = [1.47e-12, 2.86e-11, 2.45e-11]
```
<!-- /example -->

### Example 5

A guess with a zero constant is rejected.

<!-- example: natsci/reference/enzyme_fitting/fit_product_inhibition_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <pluss/tils/kit/parallel.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // substrate curves of an enzyme with Vmax = 2, Km = 5 and a product-inhibition constant Kp = 3, integrated from each starting concentration
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 9, 1, pluss::ScalarType::Float64).mul(0.75);
  const auto rate = [&](const pluss::Series &s) { return s.mul(2.0).div(s.mul(-1.0).add(initial).div(3.0).add(1.0).mul(5.0).add(s)).neg(); };
  // each end time is an independent run, so they go in parallel
  const auto runs = parfor(times, [&](double t) { return pluss::subsp::natsci::common::dynamics::simulate(rate, initial, 0.0, t, 400); });
  const ef::ProgressData data{.times = times, .substrate = runs.transpose(0, 1), .initial = initial};
  try {
    ef::fit_product_inhibition(data, pluss::make_series({1.0, 0.0, 2.0}).reshape({1, 3}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: fit_product_inhibition: every starting value must be non-zero and finite (a zero constant makes the rate law undefined)
```
<!-- /example -->

## See Also

- [`ef::fit_integrated`](fit_integrated.md) is the model without inhibition.
- [`ef::initial_guess`](initial_guess.md) with `product_inhibition = true` gives a starting point.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fit_integrated.html">
    <span class="label">Previous</span>
    <span class="title">fit_integrated</span>
  </a>
</div>
<!-- apiref:nav:end -->
