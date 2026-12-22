# `demo::simulate_growth`

[Back to Demography](../demography.md)

Estimate the stochastic growth rate of a stage model in a random environment by simulation.

## Signature

```cpp
demography::StochasticGrowth demography::simulate_growth(
    const demography::Environment& env,
    std::int64_t steps,
    std::int64_t replicates,
    std::uint64_t seed = 0);
```

## What It Does

Starts `replicates` independent populations at the stable stage vector of the mean matrix, draws an environment each step (independently, or from a Markov chain when `transition` is given), projects, renormalises, and accumulates `ln` of the size ratio. The mean over steps and replicates estimates `ln lambda_s`, and the spread of the replicate means gives its standard error. All replicates run as lanes in one batch.

`demography::Environment` has the fields:

| Field | Type | Meaning |
|---|---|---|
| `matrices` | `Series` | The `K` matrices, `[K, k, k]`. |
| `prob` | `Series` | Probability of each environment, `[K]`; the start of the chain when `transition` is given. |
| `transition` | `Series` | Optional `[K, K]` row-stochastic matrix of environment changes. |

## Parameters

`env`
: The environment, see the fields above.

`steps`
: Steps per replicate, positive. More steps reduce the bias from the start.

`replicates`
: Number of independent lanes, positive. More replicates reduce the standard error.

`seed`
: Random seed. With the default 0 a fresh seed is drawn each call; a fixed value repeats the run.

## Returns

A `demography::StochasticGrowth` with fields:

| Field | Type | Meaning |
|---|---|---|
| `per_replicate` | `Series` | Mean log growth of each replicate. |
| `mean` | `double` | Mean over replicates, the estimate of `ln lambda_s`. |
| `standard_error` | `double` | Standard error of that mean. |

## Errors

Raises `pluss::Error` when `steps` or `replicates` is not positive.

## Practical Examples

### Example 1

A good and a bad environment drawn independently: the simulated rate, with its standard error, against the Tuljapurkar approximation.

<!-- example: natsci/reference/demography/simulate_growth_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const demo::Environment env{.matrices = matrices, .prob = prob};
  const auto sim = demo::simulate_growth(env, 400, 2000, 7);
  out.writeln("simulated ln lambda_s =", sim.mean, " +/-", sim.standard_error);
  out.writeln("Tuljapurkar           =", demo::tuljapurkar(matrices, prob).log_lambda_s.item<double>());
}
```

Output

```text
simulated ln lambda_s = 0.2641  +/- 0.0003
Tuljapurkar           = 0.2666
```
<!-- /example -->

### Example 2

Without variability the estimate is exact: identical matrices give `ln lambda`, with zero standard error.

<!-- example: natsci/reference/demography/simulate_growth_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto same = pluss::series::pile({matrices.select(0, 0), matrices.select(0, 0)}, 0);
  const demo::Environment env{.matrices = same, .prob = prob};
  const auto sim = demo::simulate_growth(env, 200, 50, 1);
  out.writeln("simulated =", sim.mean, " +/-", sim.standard_error);
  out.writeln("ln lambda =", st::dominant(matrices.select(0, 0)).lambda.log().item<double>());
}
```

Output

```text
simulated = 0.47284304  +/- 0.00000000
ln lambda = 0.47284304
```
<!-- /example -->

### Example 3

A Markov environment: good years tend to follow good years. Persistence changes the growth rate relative to independent draws with the same long-run frequencies, and the sign depends on the matrices; here it is slightly higher.

<!-- example: natsci/reference/demography/simulate_growth_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto chain = pluss::make_series({0.9, 0.1, 0.15, 0.85}).reshape({2, 2});
  const auto stationary = pluss::make_series({0.6, 0.4});
  const demo::Environment iid{.matrices = matrices, .prob = stationary};
  const demo::Environment markov{.matrices = matrices, .prob = stationary, .transition = chain};
  const auto a = demo::simulate_growth(iid, 400, 2000, 7);
  const auto b = demo::simulate_growth(markov, 400, 2000, 7);
  out.writeln("independent =", a.mean, " +/-", a.standard_error);
  out.writeln("persistent  =", b.mean, " +/-", b.standard_error);
}
```

Output

```text
independent = 0.2641  +/- 0.0003
persistent  = 0.2671  +/- 0.0007
```
<!-- /example -->

### Example 4

Invalid input is reported as `pluss::Error`: zero replicates.

<!-- example: natsci/reference/demography/simulate_growth_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto m = pluss::make_series({0.5, 0.5, 0.3, 0.4,  0.4, 0.6, 0.2, 0.3}).reshape({2, 2, 2});
  const demo::Environment env{.matrices = m, .prob = pluss::make_series({0.5, 0.5})};
  try {
    demo::simulate_growth(env, 10, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: simulate_growth: steps and replicates must be positive
```
<!-- /example -->

## See Also

- [`demography::tuljapurkar`](tuljapurkar.md) is the analytic approximation.
- [`demography::quasi_extinction_probability`](quasi_extinction_probability.md) turns simulated paths into a risk.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tuljapurkar.html">
    <span class="label">Previous</span>
    <span class="title">tuljapurkar</span>
  </a>
  <a class="next-link" href="quasi_extinction_probability.html">
    <span class="label">Next</span>
    <span class="title">quasi_extinction_probability</span>
  </a>
</div>
<!-- apiref:nav:end -->
