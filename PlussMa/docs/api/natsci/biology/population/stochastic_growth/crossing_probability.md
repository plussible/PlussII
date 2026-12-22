# `sg::crossing_probability`

[Back to Stochastic growth](../stochastic_growth.md)

The probability that a simulated log population has fallen below a barrier, corrected between samples.

## Signature

```cpp
pluss::Series sg::crossing_probability(
    const pluss::Series& x,
    double barrier,
    double s,
    double block_time);
```

## What It Does

Counting how many simulated paths dipped below a quasi-extinction barrier `b` needs many lanes, and misses dips between samples. Between two samples `x_i` and `x_{i+1}` above `b`, the chance that the Brownian bridge touched `b` is `exp(-2 (x_i - b)(x_{i+1} - b) / (s^2 dt))`. This function multiplies the complements along each lane and returns `1 - prod(1 - p_i)`, a smooth per-lane probability that needs far fewer lanes than counting. A lane that starts below the barrier, or that is sampled below it, counts as crossed. The correction is exact for additive noise of standard deviation `s`.

## Parameters

`x`
: Log-population samples `[T + 1, lanes...]`, such as `Paths::x` from [`sg::simulate`](simulate.md).

`barrier`
: Barrier on the log scale, `ln` of the density threshold. Raising it raises every probability.

`s`
: Constant noise standard deviation of the log process, which must match the one simulated.

`block_time`
: Time between samples, `Paths::block_time`. Shorter blocks leave less room for a missed dip.

## Returns

A `Series` of shape `lanes...` with the crossing probability of each lane. Average it over lanes to estimate the first-passage probability of the population.

## Errors

None are raised.

## Practical Examples

### Example 1

The probability of reaching a quasi-extinction level of 2 individuals within 2 time units from 10: averaging the corrected probability over 20000 lanes gives the Brownian first-passage result.

<!-- example: natsci/reference/stochastic_growth/crossing_probability_1.cpp -->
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
  const double barrier = std::log(2.0);
  const auto p = sg::crossing_probability(path.x, barrier, s, path.block_time);
  const double mu = r - 0.5 * s * s, d = std::log(10.0) - barrier;
  const auto phi = [](const pluss::Series &z) { return z.mul(1.0 / std::sqrt(2.0)).erf().add(1.0).mul(0.5); };
  const auto z1 = pluss::make_series({(-d - mu * horizon) / (s * std::sqrt(horizon))});
  const auto z2 = pluss::make_series({(-d + mu * horizon) / (s * std::sqrt(horizon))});
  out.writeln("bridge-corrected estimate =", p.mean().item<double>());
  out.writeln("exact first passage       =", phi(z1).add(phi(z2).mul(std::exp(-2.0 * mu * d / (s * s)))).items<double>());
}
```

Output

```text
bridge-corrected estimate = 0.0031
exact first passage       = [0.0031]
```
<!-- /example -->

### Example 2

A coarse path of two samples per lane, started at 2.0. The first lane ends just above the barrier at 1.1, so a dip between the samples is likely; the second ends below it, so it has crossed; the third ends far above it and almost surely did not dip.

<!-- example: natsci/reference/stochastic_growth/crossing_probability_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto x = pluss::make_series({2.0, 2.0, 2.0, 1.1, 0.4, 3.0}).reshape({2, 3});
  out.writeln("one block, barrier 1.0: per-lane probability =", sg::crossing_probability(x, 1.0, 0.5, 1.0).items<double>());
}
```

Output

```text
one block, barrier 1.0: per-lane probability = [0.4493, 1.0000, 0.0000]
```
<!-- /example -->

### Example 3

The probability grows with the horizon: the same simulated paths read at 1, 2, 3 and 4 blocks.

<!-- example: natsci/reference/stochastic_growth/crossing_probability_3.cpp -->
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
  const auto path = sg::simulate(drift, diffusion, x0, 4.0, 8, 4, 3);
  const double barrier = std::log(2.0);
  for (int blocks : {2, 4, 6, 8})
    out.writeln("t =", path.block_time * blocks, " P =", sg::crossing_probability(path.x.slice(0, 0, blocks + 1, 1), barrier, s, path.block_time).mean().item<double>());
}
```

Output

```text
t = 1.0000  P = 0.0001
t = 2.0000  P = 0.0030
t = 3.0000  P = 0.0080
t = 4.0000  P = 0.0123
```
<!-- /example -->

## See Also

- [`sg::simulate`](simulate.md) produces the samples.
- [`sg::stochastic_growth_rate`](stochastic_growth_rate.md) gives the drift that sets the first-passage law.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="simulate.html">
    <span class="label">Previous</span>
    <span class="title">simulate</span>
  </a>
  <a class="next-link" href="feller_extinction_probability.html">
    <span class="label">Next</span>
    <span class="title">feller_extinction_probability</span>
  </a>
</div>
<!-- apiref:nav:end -->
