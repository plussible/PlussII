# `demo::tuljapurkar`

[Back to Demography](../demography.md)

The small-noise approximation of the stochastic growth rate of a stage model in a random environment.

## Signature

```cpp
demography::TuljapurkarApproximation demography::tuljapurkar(
    const pluss::Series& matrices,
    const pluss::Series& prob,
    bool popbio_covariance = false);
```

## What It Does

When the environment picks one of `K` matrices at random each step, the long-run growth rate of `ln N` is below the log of the growth rate of the mean matrix. Tuljapurkar's approximation for small variability is

```{math}
\ln\lambda_s \approx \ln\lambda(\bar A) - \frac{\tau^2}{2\lambda^2},\qquad \tau^2 = \sum_k p_k \,\langle S,\, A_k - \bar A\rangle^2,
```

with `S` the sensitivity matrix of the mean matrix. Call it for a fast estimate, and check it against [`demography::simulate_growth`](simulate_growth.md) when the variability is large.

## Parameters

`matrices`
: The environment matrices `[..., K, k, k]`.

`prob`
: Probability of each environment, `[..., K]` or `[K]`, summing to 1.

`popbio_covariance`
: When true, rescales the variance term by `K / (K - 1)`, as the R package popbio does. The default uses the plain population covariance.

## Returns

A `demography::TuljapurkarApproximation` with fields:

| Field | Type | Meaning |
|---|---|---|
| `log_lambda_s` | `Series` | The approximate `ln lambda_s`. |
| `log_lambda_mean` | `Series` | `ln lambda` of the mean matrix. |
| `tau2` | `Series` | The variance `tau^2` of the first-order response. |

## Errors

None are raised.

## Practical Examples

### Example 1

A good and a bad environment, with probabilities 0.6 and 0.4: the approximation lies below the log growth rate of the mean matrix.

<!-- example: natsci/reference/demography/tuljapurkar_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto t = demo::tuljapurkar(matrices, prob);
  out.writeln("ln lambda (mean matrix)  =", t.log_lambda_mean.item<double>());
  out.writeln("tau^2                    =", t.tau2.item<double>());
  out.writeln("ln lambda_s (approx.)    =", t.log_lambda_s.item<double>());
}
```

Output

```text
ln lambda (mean matrix)  = 0.29472
tau^2                    = 0.10145
ln lambda_s (approx.)    = 0.26659
```
<!-- /example -->

### Example 2

No variability, no correction: identical matrices give `tau^2 = 0`.

<!-- example: natsci/reference/demography/tuljapurkar_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto same = pluss::series::pile({matrices.select(0, 0), matrices.select(0, 0)}, 0);
  const auto t = demo::tuljapurkar(same, prob);
  out.writeln("tau^2 =", t.tau2.item<double>(), " ln lambda_s - ln lambda =", t.log_lambda_s.sub(t.log_lambda_mean).item<double>());
}
```

Output

```text
tau^2 = 0.00000000  ln lambda_s - ln lambda = 0.00000000
```
<!-- /example -->

### Example 3

The `popbio_covariance` option rescales the variance term by `K / (K - 1)`, here a factor of 2.

<!-- example: natsci/reference/demography/tuljapurkar_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto plain = demo::tuljapurkar(matrices, prob);
  const auto scaled = demo::tuljapurkar(matrices, prob, true);
  out.writeln("tau^2 plain  =", plain.tau2.item<double>());
  out.writeln("tau^2 scaled =", scaled.tau2.item<double>(), " ratio =", scaled.tau2.div(plain.tau2).item<double>());
}
```

Output

```text
tau^2 plain  = 0.101447
tau^2 scaled = 0.202894  ratio = 2.000000
```
<!-- /example -->

## See Also

- [`demography::simulate_growth`](simulate_growth.md) estimates the same quantity by simulation.
- [`structured::sensitivity`](../structured/sensitivity.md) is used inside.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ltre_fixed.html">
    <span class="label">Previous</span>
    <span class="title">ltre_fixed</span>
  </a>
  <a class="next-link" href="simulate_growth.html">
    <span class="label">Next</span>
    <span class="title">simulate_growth</span>
  </a>
</div>
<!-- apiref:nav:end -->
