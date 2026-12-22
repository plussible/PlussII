# `bd::quasi_extinction_cdf`

[Back to Birth-death populations](../birth_death.md)

The probability that a count-based population reaches a quasi-extinction threshold by time `t`.

## Signature

```cpp
pluss::Series bd::quasi_extinction_cdf(
    const pluss::Series& mu,
    const pluss::Series& sigma2,
    const pluss::Series& x_d,
    const pluss::Series& t);
```

## What It Does

Models `ln N` as Brownian motion with drift `mu` and variance `sigma^2` per unit time. The probability that it falls the distance `x_d = ln(N0 / Nc)` to the quasi-extinction threshold `Nc` by time `t` is the first-passage law

```{math}
\Phi\!\left(\frac{-x_d - \mu t}{\sigma\sqrt t}\right) + e^{-2\mu x_d/\sigma^2}\,\Phi\!\left(\frac{-x_d + \mu t}{\sigma\sqrt t}\right).
```

The estimates of `mu` and `sigma^2` come from [`bd::dennis_estimate`](dennis_estimate.md) applied to a census series.

## Parameters

`mu`
: Drift of `ln N` per unit time. A larger value lowers the risk.

`sigma2`
: Variance per unit time, strictly positive. A larger value raises the risk.

`x_d`
: Log distance to the threshold, `ln(N0 / Nc)`, positive.

`t`
: Horizon, strictly positive.

All four are `Series` and broadcast together.

## Returns

A `Series` of probabilities.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `sigma2` or `t` is not strictly positive.

## Practical Examples

### Example 1

A population of 10 with threshold 2 (`x_d = ln 5`), drift 0.275 and variance 0.25: the risk by time 2.

<!-- example: natsci/reference/birth_death/quasi_extinction_cdf_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto one = pluss::make_series({1.0});
  const auto p = bd::quasi_extinction_cdf(one.mul(0.275), one.mul(0.25), one.mul(std::log(5.0)), one.mul(2.0));
  out.writeln("P =", p.items<double>());
}
```

Output

```text
P = [0.003073]
```
<!-- /example -->

### Example 2

The risk rises with the horizon and tends to the ultimate value `exp(-2 mu x_d / sigma^2)`.

<!-- example: natsci/reference/birth_death/quasi_extinction_cdf_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto t = pluss::make_series({1.0, 5.0, 20.0, 100.0, 1000.0});
  const auto one = t.mul(0.0).add(1.0);
  const auto p = bd::quasi_extinction_cdf(one.mul(0.05), one.mul(0.04), one.mul(std::log(5.0)), t);
  out.writeln("t =", t.items<double>());
  out.writeln("P =", p.items<double>());
  out.writeln("ultimate =", std::exp(-2.0 * 0.05 * std::log(5.0) / 0.04));
}
```

Output

```text
t = [1.000000, 5.000000, 20.000000, 100.000000, 1000.000000]
P = [0.000000, 0.000037, 0.006198, 0.017559, 0.017889]
ultimate = 0.017889
```
<!-- /example -->

### Example 3

A decline (`mu < 0`) is certain to reach the threshold eventually, and non-positive variance or horizon is rejected.

<!-- example: natsci/reference/birth_death/quasi_extinction_cdf_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto one = pluss::make_series({1.0});
  const auto t = pluss::make_series({10.0, 100.0, 1000.0});
  const auto ones = t.mul(0.0).add(1.0);
  out.writeln("P(t = 10, 100, 1000) =", bd::quasi_extinction_cdf(ones.mul(-0.05), ones.mul(0.04), ones.mul(std::log(5.0)), t).items<double>());
  try {
    bd::quasi_extinction_cdf(one, one.mul(0.0), one, one);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
P(t = 10, 100, 1000) = [0.063515, 0.981562, 1.000000]
natsci: quasi_extinction_cdf: sigma2 must be strictly positive
```
<!-- /example -->

## See Also

- [`bd::dennis_estimate`](dennis_estimate.md) estimates `mu` and `sigma2` from counts.
- [`stochastic_growth::crossing_probability`](../stochastic_growth/crossing_probability.md) estimates the same probability from simulated paths.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ultimate_extinction.html">
    <span class="label">Previous</span>
    <span class="title">ultimate_extinction</span>
  </a>
  <a class="next-link" href="dennis_estimate.html">
    <span class="label">Next</span>
    <span class="title">dennis_estimate</span>
  </a>
</div>
<!-- apiref:nav:end -->
