# `pva::extinction_risk`

[Back to Count-based viability analysis](../count_pva.md)

The probability that the population falls to a threshold within each of several horizons.

## Signature

```cpp
pluss::Series pva::extinction_risk(
    const pva::Fit& f,
    double threshold,
    const pluss::Series& horizons);
```

## What It Does

Takes the fitted drift and variance and the filtered distribution of the current log abundance, which carries the observation error, and averages the first-passage probability of [`birth_death::quasi_extinction_cdf`](../birth_death/quasi_extinction_cdf.md) over it. When the current abundance is known exactly (no observation error) the average is a single evaluation. The risk is a plug-in value: uncertainty in the parameters is shown by the standard errors of the fit, not folded into the risk.

## Parameters

`f`
: A fit from [`pva::fit`](fit.md).

`threshold`
: Quasi-extinction level in the units of the counts, positive. Raising it raises the risk.

`horizons`
: Time horizons in the units of the census times. The risk rises with the horizon.

## Returns

A `Series` with one probability per horizon.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `threshold` is not positive.

## Practical Examples

### Example 1

Risk of falling to 50 individuals within 5, 10, 25, 50 and 100 years, from a fitted series.

<!-- example: natsci/reference/count_pva/extinction_risk_1.cpp -->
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
  out.writeln("horizons =", std::vector<double>{5.0, 10.0, 25.0, 50.0, 100.0});
  out.writeln("risk     =", pva::extinction_risk(f, 50.0, pluss::make_series({5.0, 10.0, 25.0, 50.0, 100.0})).items<double>());
}
```

Output

```text
horizons = [5.0000, 10.0000, 25.0000, 50.0000, 100.0000]
risk     = [0.0000, 0.0000, 0.0008, 0.0076, 0.0249]
```
<!-- /example -->

### Example 2

Raising the threshold raises the risk: three thresholds over 25 years.

<!-- example: natsci/reference/count_pva/extinction_risk_2.cpp -->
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
  for (double threshold : {50.0, 100.0, 150.0})
    out.writeln("threshold =", threshold, " risk over 25 years =", pva::extinction_risk(f, threshold, pluss::make_series({25.0})).items<double>());
}
```

Output

```text
threshold = 50.0000  risk over 25 years = [0.0008]
threshold = 100.0000  risk over 25 years = [0.0393]
threshold = 150.0000  risk over 25 years = [0.2104]
```
<!-- /example -->

### Example 3

The effect of the uncertainty in the current abundance: with the last count treated as exact (`filtered_var = 0`) the risk is the plain first-passage probability from it, which `birth_death::quasi_extinction_cdf` gives; the fitted distribution, which carries the observation error, changes the risk. A threshold of zero is rejected.

<!-- example: natsci/reference/count_pva/extinction_risk_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 0.01
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(0.01));
  const auto counts = truth.add(noise).exp();
  const auto f = pva::fit(counts);
  auto exact = f;
  exact.filtered_var = 0.0;  // treat the last count as the exact abundance
  const auto horizon = pluss::make_series({10.0, 50.0});
  const auto one = horizon.mul(0.0).add(1.0);
  const double distance = f.filtered_mean - std::log(50.0);
  out.writeln("uncertain current abundance =", pva::extinction_risk(f, 50.0, horizon).items<double>());
  out.writeln("exact current abundance     =", pva::extinction_risk(exact, 50.0, horizon).items<double>());
  out.writeln("quasi_extinction_cdf        =", pluss::subsp::natsci::biology::population::birth_death::quasi_extinction_cdf(one.mul(f.parameters.mu), one.mul(f.parameters.sigma2), one.mul(distance), horizon).items<double>());
  try {
    pva::extinction_risk(f, 0.0, horizon);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
uncertain current abundance = [0.000001, 0.007604]
exact current abundance     = [0.000001, 0.007164]
quasi_extinction_cdf        = [0.000001, 0.007164]
natsci: count_pva::extinction_risk: threshold must be positive
```
<!-- /example -->

## See Also

- [`pva::ultimate_extinction_risk`](ultimate_extinction_risk.md) is the limit of long horizons.
- [`birth_death::quasi_extinction_cdf`](../birth_death/quasi_extinction_cdf.md) is the building block.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fit.html">
    <span class="label">Previous</span>
    <span class="title">fit</span>
  </a>
  <a class="next-link" href="ultimate_extinction_risk.html">
    <span class="label">Next</span>
    <span class="title">ultimate_extinction_risk</span>
  </a>
</div>
<!-- apiref:nav:end -->
