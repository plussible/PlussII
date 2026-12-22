# `sg::stochastic_growth_rate`

[Back to Stochastic growth](../stochastic_growth.md)

The long-run growth rate of the log population in a fluctuating environment, `r - s^2 / 2`.

## Signature

```cpp
constexpr double sg::stochastic_growth_rate(
    double r,
    double s) noexcept;
```

## What It Does

For density-independent growth `dN = r N dt + s N dW`, the logarithm of the population drifts at `r - s^2 / 2`, not at `r`. A population can therefore have a positive mean growth rate `r` and still go extinct with probability 1, which happens exactly when the result is negative, that is when `r < s^2 / 2`. Call it to decide whether environmental noise doomed a population, or to centre the log-space drift passed to [`sg::simulate`](simulate.md).

## Parameters

`r`
: Mean per-capita growth rate (Ito sense), per unit time. Raising it raises the result one for one.

`s`
: Environmental standard deviation per square-root unit time. Only `s^2` enters; the result falls with the square of the noise.

## Returns

A `double`, `r - s^2 / 2`.

## Errors

None are raised.

## Practical Examples

### Example 1

The rate for three noise levels at `r = 0.4`: noise lowers the growth rate of the log population.

<!-- example: natsci/reference/stochastic_growth/stochastic_growth_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  for (double s : {0.0, 0.5, 1.0})
    out.writeln("s =", s, " rate =", sg::stochastic_growth_rate(0.4, s));
}
```

Output

```text
s = 0.0000  rate = 0.4000
s = 0.5000  rate = 0.2750
s = 1.0000  rate = -0.1000
```
<!-- /example -->

### Example 2

The extinction threshold: the sign changes at `s = sqrt(2 r)`.

<!-- example: natsci/reference/stochastic_growth/stochastic_growth_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double r = 0.4, threshold = std::sqrt(2.0 * r);
  out.writeln("threshold s =", threshold);
  for (double s : {0.8, threshold, 1.0})
    out.writeln("s =", s, " rate =", sg::stochastic_growth_rate(r, s));
}
```

Output

```text
threshold s = 0.8944
s = 0.8000  rate = 0.0800
s = 0.8944  rate = 0.0000
s = 1.0000  rate = -0.1000
```
<!-- /example -->

### Example 3

Against simulation: the average growth of 20000 simulated log populations over 2 time units matches the rate times the time.

<!-- example: natsci/reference/stochastic_growth/stochastic_growth_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double r = 0.4, s = 0.5, horizon = 2.0;
  const auto drift = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(r - 0.5 * s * s); };
  const auto diffusion = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(s); };
  const auto x0 = pluss::series::full({20000}, std::log(10.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3);
  const auto gain = path.x.select(0, 4).sub(path.x.select(0, 0)).mean();
  out.writeln("simulated mean gain =", gain.item<double>());
  out.writeln("rate * time         =", sg::stochastic_growth_rate(r, s) * horizon);
}
```

Output

```text
simulated mean gain = 0.5478
rate * time         = 0.5500
```
<!-- /example -->

## See Also

- [`sg::lognormal_mean`](lognormal_mean.md) and [`sg::lognormal_variance`](lognormal_variance.md) give the moments of the density.
- [`sg::simulate`](simulate.md) checks the rate by simulation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="lognormal_mean.html">
    <span class="label">Next</span>
    <span class="title">lognormal_mean</span>
  </a>
</div>
<!-- apiref:nav:end -->
