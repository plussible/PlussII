<!-- generated from ArimaFit.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `pluss::subsp::stats::ts::ArimaFit`

The result of an ARIMA fit: the estimated coefficients and the methods that evaluate the fitted model.

## Signature

```cpp
ts::ArimaFit fit = ts::Arima::fit_mle(y, options);
```

## Construction

Obtained from [`Arima::fit_mle`](Arima.md); it can also be filled in by hand to evaluate or simulate a model with known coefficients.

## State

| Field | Meaning |
|---|---|
| `mean` | the sample mean removed before fitting (when `demean` was on) |
| `intercept` | the additional constant estimated by the fit |
| `sigma` | the innovation standard deviation |
| `ar`, `ma` | the autoregressive and moving-average coefficients, in the convention `x_t = a_1 x_{t−1} + … + e_t + b_1 e_{t−1} + …` |
| `sar`, `sma` | the seasonal autoregressive and moving-average coefficients |
| `beta` | the regression coefficients (empty without regressors) |
| `diff_order`, `seasonal_diff_order`, `seasonal_period` | the differencing and period that the methods apply |
| `exact_likelihood` | which likelihood `loglik`, `loglik_per_obs`, `score` and `observed_inf` evaluate |

The level a stationary model reverts to is `mean + intercept / (1 − Σ a)`.

## Methods

### `infer`

```cpp
pluss::Series infer(const pluss::Series& y, pluss::codem::Config cfg = {}) const;
pluss::Series infer(const pluss::Series& y, const pluss::Series& x, pluss::codem::Config cfg = {}) const;
```

The one-step-ahead prediction errors (innovations) of the fitted model on `y`: each observation minus its prediction from the past. For a correctly specified model they are close to white noise with standard deviation `sigma`, which is how a fit is checked. The result has the length of `y`; positions consumed by differencing hold `NaN`.

`const pluss::Series& y`
: The observed series in time order (a vector or an `n × 1` matrix).

`const pluss::Series& x`
: Exogenous regressors: an `n × k` matrix (or a vector) with one row per observation of `y`.

`pluss::codem::Config cfg`
: Output configuration (dtype and platform of the returned series); the fit itself runs in double precision.

**Returns.** A `Series` of innovations, the same length as `y`.

### `loglik`

```cpp
double loglik(const pluss::Series& y) const;
double loglik(const pluss::Series& y, const pluss::Series& x) const;
```

The log-likelihood of `y` under the fitted parameters, exact or conditional according to `exact_likelihood`. Use it to compare fits by information criteria: Akaike's `2k − 2 loglik` or Schwarz's `k log n − 2 loglik`, with `k` the number of estimated parameters (coefficients, the mean and the variance).

`const pluss::Series& y`
: The observed series in time order (a vector or an `n × 1` matrix).

`const pluss::Series& x`
: Exogenous regressors: an `n × k` matrix (or a vector) with one row per observation of `y`.

**Returns.** The total log-likelihood as a `double`.

### `loglik_per_obs`

```cpp
pluss::Series loglik_per_obs(const pluss::Series& y, pluss::codem::Config cfg = {}) const;
pluss::Series loglik_per_obs(const pluss::Series& y, const pluss::Series& x, pluss::codem::Config cfg = {}) const;
```

The contribution of each observation to the log-likelihood. Their sum is `loglik`; looking at them shows which observations the model finds surprising.

`const pluss::Series& y`
: The observed series in time order (a vector or an `n × 1` matrix).

`const pluss::Series& x`
: Exogenous regressors: an `n × k` matrix (or a vector) with one row per observation of `y`.

`pluss::codem::Config cfg`
: Output configuration (dtype and platform of the returned series); the fit itself runs in double precision.

**Returns.** A `Series`, one value per observation.

### `score`

```cpp
pluss::Series score(const pluss::Series& y, pluss::codem::Config cfg = {}) const;
pluss::Series score(const pluss::Series& y, const pluss::Series& x, pluss::codem::Config cfg = {}) const;
```

The gradient of the log-likelihood with respect to the estimated parameters (numerical, step `finite_diff_eps`): the intercept, the autoregressive coefficients, the seasonal autoregressive coefficients, the moving-average coefficients, the seasonal moving-average coefficients and the regression coefficients, in that order. At a maximum it is close to zero, which is a quick check that the search converged.

`const pluss::Series& y`
: The observed series in time order (a vector or an `n × 1` matrix).

`const pluss::Series& x`
: Exogenous regressors: an `n × k` matrix (or a vector) with one row per observation of `y`.

`pluss::codem::Config cfg`
: Output configuration (dtype and platform of the returned series); the fit itself runs in double precision.

**Returns.** A `Series` with one entry per estimated parameter.

### `observed_inf`

```cpp
pluss::Series observed_inf(const pluss::Series& y, pluss::codem::Config cfg = {}) const;
pluss::Series observed_inf(const pluss::Series& y, const pluss::Series& x, pluss::codem::Config cfg = {}) const;
```

The observed information matrix: minus the numerical Hessian of the log-likelihood at the fitted parameters, in the parameter order of `score`. Its inverse estimates the covariance of the estimates.

`const pluss::Series& y`
: The observed series in time order (a vector or an `n × 1` matrix).

`const pluss::Series& x`
: Exogenous regressors: an `n × k` matrix (or a vector) with one row per observation of `y`.

`pluss::codem::Config cfg`
: Output configuration (dtype and platform of the returned series); the fit itself runs in double precision.

**Returns.** A square `Series` with one row and column per estimated parameter.

### `forecast`

```cpp
pluss::Series forecast(std::int64_t horizon, const pluss::Series& y, pluss::codem::Config cfg = {}) const;
pluss::Series forecast(std::int64_t horizon, const pluss::Series& y, const pluss::Series& x_hist, const pluss::Series& x_future, pluss::codem::Config cfg = {}) const;
```

Point forecasts `horizon` steps beyond the end of `y`, computed recursively from the fitted model (differenced models are integrated back to the level of `y`). Forecasts of a stationary model decay towards its mean; those of a differenced model continue from the last value at the estimated drift. A model fitted with regressors needs their future values `x_future` (one row per step).

`std::int64_t horizon`
: How many steps ahead to forecast (greater than 0).

`const pluss::Series& y`
: The observed series in time order (a vector or an `n × 1` matrix).

`const pluss::Series& x_hist`
: The regressors over the history of `y`.

`const pluss::Series& x_future`
: The regressors over the forecast steps, `horizon` rows.

`pluss::codem::Config cfg`
: Output configuration (dtype and platform of the returned series); the fit itself runs in double precision.

**Returns.** A `Series` of `horizon` forecasts.

**Errors.** `horizon` must be positive.

### `interval`

```cpp
ts::ForecastBand interval(std::int64_t horizon, const pluss::Series& y, double level = 0.95, pluss::codem::Config cfg = {}) const;
```

The point forecast of `forecast` together with a prediction band. The standard error of step `h` is `sigma` times the square root of the summed squares of the first `h` moving-average weights of the model, with its differencing included, so it grows with the step: slowly for a stationary model, which levels off at the spread of the series, and without limit for a differenced one. The band is the forecast plus and minus the normal quantile of `level` times that standard error.

`std::int64_t horizon`
: How many steps ahead (greater than 0).

`const pluss::Series& y`
: The observed series in time order.

`double level`
: The coverage of the band, strictly between 0 and 1 (default 0.95). A larger level widens the band.

`pluss::codem::Config cfg`
: Output configuration (dtype and platform of the returned series).

**Returns.** A [`ForecastBand`](ForecastBand.md).

**Errors.** `horizon` must be positive and `level` must lie strictly between 0 and 1.

### `simulate`

```cpp
pluss::Series simulate(std::int64_t num_observations, pluss::codem::Config cfg = {}, std::uint64_t seed = 0) const;
pluss::Series simulate(const pluss::Series& x, pluss::codem::Config cfg = {}, std::uint64_t seed = 0) const;
```

Draws a series from the fitted model with Gaussian innovations of standard deviation `sigma`. The same `seed` gives the same series. With regressors, pass them as `x` (one row per simulated observation).

`std::int64_t num_observations`
: Length of the simulated series.

`const pluss::Series& x`
: Exogenous regressors: an `n × k` matrix (or a vector) with one row per observation of `y`.

`pluss::codem::Config cfg`
: Output configuration (dtype and platform of the returned series); the fit itself runs in double precision.

`std::uint64_t seed`
: Seed of the random stream (default 0, a fixed stream).

**Returns.** A `Series` of simulated observations.

## Practical Examples

### Example 1

Evaluate a fitted model: the innovations should look like white noise with the fitted standard deviation, the score should be near zero, and the forecasts decay towards the mean.

```cpp
#include <pluss/ma.h>

#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

namespace ts = pluss::subsp::stats::ts;
using pluss::Series;

const auto f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64);
void show(const char* label, const Series& s) {
  std::cout << std::left << std::setw(14) << label << std::right << std::fixed << std::setprecision(4);
  for (double v : s.host<double>()) std::cout << std::setw(9) << v;
  std::cout << "\n";
}
std::vector<double> noise(int n) {
  std::vector<double> e(n);
  for (int i = 0; i < n; ++i) {
    double u = std::sin(12.9898 * (i + 1.0) + 78.233) * 43758.5453;
    u -= std::floor(u);
    e[i] = u - 0.5;
  }
  return e;
}
Series ar1(int n, double phi) {
  const auto e = noise(n);
  std::vector<double> x(n);
  double carry = 0.0;
  for (int i = 0; i < n; ++i) {
    carry = phi * carry + e[i];
    x[i] = carry;
  }
  return pluss::make_series(x, {n}, f64);
}
Series walk(int n) {
  const auto e = noise(n);
  std::vector<double> x(n);
  double sum = 0.0;
  for (int i = 0; i < n; ++i) {
    sum += e[i];
    x[i] = sum;
  }
  return pluss::make_series(x, {n}, f64);
}

int main() {
  const Series y = ar1(200, 0.7);
  const auto fit = ts::Arima::fit_mle(y);
  const Series innovations = fit.infer(y);
  std::cout << std::fixed << std::setprecision(4);
  std::cout << "innovation sd " << innovations.std().item<double>() << " (fitted sigma " << fit.sigma << ")\n";
  show("score", fit.score(y));
  show("forecast", fit.forecast(5, y));
}
```

Output

```text
innovation sd 0.2849 (fitted sigma 0.2841)
score            0.0000   0.0000
forecast         0.2706   0.1929   0.1423   0.1094   0.0880
```

### Example 2

Simulate from the fitted model; the same seed reproduces the same series, and the fitted model can be evaluated on the simulated data.

```cpp
#include <pluss/ma.h>

#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

namespace ts = pluss::subsp::stats::ts;
using pluss::Series;

const auto f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64);
void show(const char* label, const Series& s) {
  std::cout << std::left << std::setw(14) << label << std::right << std::fixed << std::setprecision(4);
  for (double v : s.host<double>()) std::cout << std::setw(9) << v;
  std::cout << "\n";
}
std::vector<double> noise(int n) {
  std::vector<double> e(n);
  for (int i = 0; i < n; ++i) {
    double u = std::sin(12.9898 * (i + 1.0) + 78.233) * 43758.5453;
    u -= std::floor(u);
    e[i] = u - 0.5;
  }
  return e;
}
Series ar1(int n, double phi) {
  const auto e = noise(n);
  std::vector<double> x(n);
  double carry = 0.0;
  for (int i = 0; i < n; ++i) {
    carry = phi * carry + e[i];
    x[i] = carry;
  }
  return pluss::make_series(x, {n}, f64);
}
Series walk(int n) {
  const auto e = noise(n);
  std::vector<double> x(n);
  double sum = 0.0;
  for (int i = 0; i < n; ++i) {
    sum += e[i];
    x[i] = sum;
  }
  return pluss::make_series(x, {n}, f64);
}

int main() {
  const Series y = ar1(200, 0.7);
  const auto fit = ts::Arima::fit_mle(y);
  const Series a = fit.simulate(300, f64, 11ULL);
  const Series b = fit.simulate(300, f64, 11ULL);
  std::cout << "same seed, same series: " << std::boolalpha << ((a - b).abs().max().item<double>() == 0.0) << "\n";
  std::cout << std::fixed << std::setprecision(2) << "log-likelihood of the simulated series under the fit: " << fit.loglik(a) << "\n";
}
```

Output

```text
same seed, same series: true
log-likelihood of the simulated series under the fit: -41.89
```

### Example 3

The per-observation log-likelihoods add up to the total; the information matrix has one row per estimated parameter.

```cpp
#include <pluss/ma.h>

#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

namespace ts = pluss::subsp::stats::ts;
using pluss::Series;

const auto f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64);
void show(const char* label, const Series& s) {
  std::cout << std::left << std::setw(14) << label << std::right << std::fixed << std::setprecision(4);
  for (double v : s.host<double>()) std::cout << std::setw(9) << v;
  std::cout << "\n";
}
std::vector<double> noise(int n) {
  std::vector<double> e(n);
  for (int i = 0; i < n; ++i) {
    double u = std::sin(12.9898 * (i + 1.0) + 78.233) * 43758.5453;
    u -= std::floor(u);
    e[i] = u - 0.5;
  }
  return e;
}
Series ar1(int n, double phi) {
  const auto e = noise(n);
  std::vector<double> x(n);
  double carry = 0.0;
  for (int i = 0; i < n; ++i) {
    carry = phi * carry + e[i];
    x[i] = carry;
  }
  return pluss::make_series(x, {n}, f64);
}
Series walk(int n) {
  const auto e = noise(n);
  std::vector<double> x(n);
  double sum = 0.0;
  for (int i = 0; i < n; ++i) {
    sum += e[i];
    x[i] = sum;
  }
  return pluss::make_series(x, {n}, f64);
}

int main() {
  const Series y = ar1(200, 0.7);
  const auto fit = ts::Arima::fit_mle(y);
  std::cout << std::fixed << std::setprecision(4) << "sum of per-observation values " << fit.loglik_per_obs(y).sum().item<double>() << ", loglik " << fit.loglik(y) << "\n";
  const Series information = fit.observed_inf(y);
  std::cout << "information matrix is " << information.sizes()[0] << " x " << information.sizes()[1] << "\n";
}
```

Output

```text
sum of per-observation values -32.3468, loglik -32.3468
information matrix is 2 x 2
```


### Example 4

A random walk, fitted as an ARIMA model with one difference. The band is centred on the forecast and widens with every step, because the uncertainty of a differenced model keeps adding up.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

pluss::Series noise(std::int64_t n) {
  const auto raw = pluss::series::arange(0.0, static_cast<double>(n), 1.0, as_f64()).mul(12.9898).add(78.233).sin().mul(43758.5453);
  return raw.sub(raw.floor()).sub(0.5);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto y = noise(150).cumsum(0);
  ts::ArimaOptions options;
  options.ar_order = 1;
  options.diff_order = 1;
  const auto fit = ts::Arima::fit_mle(y, options);
  const auto band = fit.interval(6, y);
  out.writeln("mean  ", band.mean);
  out.writeln("lower ", band.lower);
  out.writeln("upper ", band.upper);
  out.writeln("se    ", band.se);
}
```

Output

```text
mean   [1.250, 1.258, 1.268, 1.278, 1.289, 1.299]
lower  [0.693, 0.500, 0.350, 0.225, 0.115, 0.016]
upper  [1.806, 2.015, 2.186, 2.332, 2.463, 2.582]
se     [0.284, 0.387, 0.468, 0.538, 0.599, 0.655]
```

### Example 5

The same fit with a band of 80% and one of 99%. A larger level gives a wider band at every step, and the point forecast (`mean`) is the same for both.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

pluss::Series noise(std::int64_t n) {
  const auto raw = pluss::series::arange(0.0, static_cast<double>(n), 1.0, as_f64()).mul(12.9898).add(78.233).sin().mul(43758.5453);
  return raw.sub(raw.floor()).sub(0.5);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto y = noise(150).cumsum(0);
  ts::ArimaOptions options;
  options.ar_order = 1;
  options.diff_order = 1;
  const auto fit = ts::Arima::fit_mle(y, options);
  for (const double level : {0.80, 0.99}) {
    const auto band = fit.interval(4, y, level);
    out.writeln("level", band.level, "mean", band.mean, "width", band.upper.sub(band.lower));
  }
}
```

Output

```text
level 0.800 mean [1.250, 1.258, 1.268, 1.278] width [0.727, 0.991, 1.200, 1.378]
level 0.990 mean [1.250, 1.258, 1.268, 1.278] width [1.462, 1.992, 2.412, 2.769]
```

### Example 6

A stationary model. The standard error of the first step is the fitted sigma, and it levels off instead of growing without limit.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

pluss::Series noise(std::int64_t n) {
  const auto raw = pluss::series::arange(0.0, static_cast<double>(n), 1.0, as_f64()).mul(12.9898).add(78.233).sin().mul(43758.5453);
  return raw.sub(raw.floor()).sub(0.5);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto t = pluss::series::arange(0.0, 150.0, 1.0, as_f64());
  const auto y = t.mul(0.3).sin().mul(2.0).add(noise(150));
  ts::ArimaOptions options;
  options.ar_order = 2;
  const auto fit = ts::Arima::fit_mle(y, options);
  const auto band = fit.interval(12, y);
  out.writeln("fitted sigma", fit.sigma);
  out.writeln("se", band.se);
}
```

Output

```text
fitted sigma 0.554
se [0.554, 0.865, 1.065, 1.193, 1.274, 1.327, 1.360, 1.382, 1.397, 1.406, 1.412, 1.416]
```

### Example 7

The band drawn with the forecast. `mean` is the line and `lower` and `upper` are the edges of the band, here for a six-step forecast of the random walk.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

pluss::Series noise(std::int64_t n) {
  const auto raw = pluss::series::arange(0.0, static_cast<double>(n), 1.0, as_f64()).mul(12.9898).add(78.233).sin().mul(43758.5453);
  return raw.sub(raw.floor()).sub(0.5);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto y = noise(150).cumsum(0);
  ts::ArimaOptions options;
  options.ar_order = 1;
  options.diff_order = 1;
  const auto band = ts::Arima::fit_mle(y, options).interval(6, y, 0.9);
  const auto step = pluss::series::arange(1.0, 7.0, 1.0, as_f64());
  out.writeln("step   ", step);
  out.writeln("lower  ", band.lower);
  out.writeln("mean   ", band.mean);
  out.writeln("upper  ", band.upper);
  out.writeln("level  ", band.level);
}
```

Output

```text
step    [1.00, 2.00, 3.00, 4.00, 5.00, 6.00]
lower   [0.78, 0.62, 0.50, 0.39, 0.30, 0.22]
mean    [1.25, 1.26, 1.27, 1.28, 1.29, 1.30]
upper   [1.72, 1.89, 2.04, 2.16, 2.27, 2.38]
level   0.90
```

### Example 8

A horizon of 0 and a level outside 0 to 1 are refused.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ts = pluss::subsp::stats::ts;
using namespace pluss::tils;

pluss::Series noise(std::int64_t n) {
  const auto raw = pluss::series::arange(0.0, static_cast<double>(n), 1.0, as_f64()).mul(12.9898).add(78.233).sin().mul(43758.5453);
  return raw.sub(raw.floor()).sub(0.5);
}

int main() {
  OutputEngine out;
  const auto y = noise(80).cumsum(0);
  ts::ArimaOptions options;
  options.diff_order = 1;
  const auto fit = ts::Arima::fit_mle(y, options);
  try {
    fit.interval(0, y);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    fit.interval(3, y, 1.5);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
subsp::stats::ts::ArimaFit::interval: horizon must be > 0
subsp::stats::ts::ArimaFit::interval: level must be between 0 and 1
```

## Changelog

- **0.1** — Initial documented surface.

## See Also

- [`Arima`](Arima.md)
- [`ForecastBand`](ForecastBand.md): what `interval` returns
- [`ArimaOptions`](ArimaOptions.md)
- [`ljung_box`](../diagnostics/ljung_box.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Arima.html">
    <span class="label">Previous</span>
    <span class="title">Arima</span>
  </a>
  <a class="next-link" href="ArimaOptions.html">
    <span class="label">Next</span>
    <span class="title">ArimaOptions</span>
  </a>
</div>
<!-- apiref:nav:end -->

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->
