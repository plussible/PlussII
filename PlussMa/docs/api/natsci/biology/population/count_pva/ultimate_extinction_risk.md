# `pva::ultimate_extinction_risk`

[Back to Count-based viability analysis](../count_pva.md)

The probability that the population ever falls to a threshold.

## Signature

```cpp
double pva::ultimate_extinction_risk(
    const pva::Fit& f,
    double threshold);
```

## What It Does

The long-horizon limit of [`pva::extinction_risk`](extinction_risk.md): `exp(-2 mu x_d / sigma2)` for the distance `x_d = ln(N / threshold)` to the threshold, averaged over the filtered distribution of the current abundance, and exactly 1 when the fitted drift is zero or negative. Compare it with the finite-horizon risk to see how much of the danger lies beyond the planning horizon.

## Parameters

`f`
: A fit from [`pva::fit`](fit.md).

`threshold`
: Quasi-extinction level in the units of the counts, positive.

## Returns

The probability as a `double`.

## Errors

None are raised.

## Practical Examples

### Example 1

The ultimate risk for three thresholds from a slowly growing population: low for a low threshold, higher near the current size.

<!-- example: natsci/reference/count_pva/ultimate_extinction_risk_1.cpp -->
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
    out.writeln("threshold =", threshold, " ultimate risk =", pva::ultimate_extinction_risk(f, threshold));
}
```

Output

```text
threshold = 50.0000  ultimate risk = 0.0572
threshold = 100.0000  ultimate risk = 0.1955
threshold = 150.0000  ultimate risk = 0.4014
```
<!-- /example -->

### Example 2

The finite-horizon risk approaches the ultimate risk as the horizon lengthens.

<!-- example: natsci/reference/count_pva/ultimate_extinction_risk_2.cpp -->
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
  const auto truth = change.cumsum(0, false).add(std::log(100.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(0.01));
  const auto counts = truth.add(noise).exp();
  const auto f = pva::fit(counts);
  const auto horizons = pluss::make_series({25.0, 100.0, 500.0, 5000.0});
  out.writeln("horizons =", horizons.items<double>());
  out.writeln("risk     =", pva::extinction_risk(f, 100.0, horizons).items<double>());
  out.writeln("ultimate =", pva::ultimate_extinction_risk(f, 100.0));
}
```

Output

```text
horizons = [25.0000, 100.0000, 500.0000, 5000.0000]
risk     = [0.2104, 0.3527, 0.4000, 0.4014]
ultimate = 0.4014
```
<!-- /example -->

### Example 3

A declining population (negative drift) is certain to reach any threshold: the ultimate risk is exactly 1.

<!-- example: natsci/reference/count_pva/ultimate_extinction_risk_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto change = pluss::series::randn({30}, pluss::ScalarType::Float64, 21).mul(std::sqrt(0.01)).sub(0.05);
  const auto counts = change.cumsum(0, false).add(std::log(150.0)).exp();
  const auto f = pva::fit(counts);
  out.writeln("fitted mu =", f.parameters.mu);
  out.writeln("ultimate risk of falling to 50 =", pva::ultimate_extinction_risk(f, 50.0));
}
```

Output

```text
fitted mu = -0.0731
ultimate risk of falling to 50 = 1.0000
```
<!-- /example -->

## See Also

- [`pva::extinction_risk`](extinction_risk.md) is the finite-horizon version.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="extinction_risk.html">
    <span class="label">Previous</span>
    <span class="title">extinction_risk</span>
  </a>
</div>
<!-- apiref:nav:end -->
