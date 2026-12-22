# `sg::simulate`

[Back to Stochastic growth](../stochastic_growth.md)

Simulate the log population of a stochastic growth model in blocks, over many lanes at once.

## Signature

```cpp
stochastic_growth::Paths sg::simulate(
    const sde::DriftFn& drift,
    const sde::DiffusionFn& diffusion,
    const pluss::Series& x0,
    double t_end,
    std::int64_t blocks,
    std::int64_t steps_per_block,
    std::uint64_t seed = 1,
    sde::SdeMethod method = sde::SdeMethod::EulerMaruyama);
```

## What It Does

Integrates the stochastic differential equation `dx = drift dt + diffusion dW` for the log population `x = ln N`, with every element of `x0` an independent lane. Working in log space keeps the population positive and makes the noise additive, so the Euler-Maruyama scheme is accurate. The run is split into `blocks` blocks of `steps_per_block` solver steps; the log population is recorded at each block boundary and every block draws independent noise. The same `seed` repeats the same paths.

`stochastic_growth::Logistic` holds the parameters of the stochastic logistic model `dN = r N (1 - N/K) dt + s N dW`; its `drift()` and `diffusion()` give the two callables for this function:

| Field or accessor | Meaning |
|---|---|
| `r` (default 1) | Intrinsic growth rate. |
| `k` (default 100) | Carrying capacity. |
| `s` (default 0.3) | Environmental standard deviation. |
| `drift()`, `diffusion()` | The log-space drift `r (1 - e^x / K) - s^2 / 2` and the constant diffusion `s`. |
| `persistent()` | True when `s^2 < 2 r`, so a stationary density exists. |
| `shape()`, `rate()` | Shape `2 r / s^2 - 1` and rate `2 r / (K s^2)` of the stationary gamma density. |
| `mean()`, `variance()` | `K (1 - s^2 / (2 r))` and `shape / rate^2` of that density. |

The options of `sde::SdeMethod` are `EulerMaruyama`, `Milstein` and `StratonovichHeun`; `Milstein` adds the correction for state-dependent noise and `StratonovichHeun` reads the equation in the Stratonovich sense.

## Parameters

`drift`
: Callable `(t, x, theta) -> Series` returning the drift of `x`, shaped like `x`. The third argument is unused here.

`diffusion`
: Callable of the same form returning the noise amplitude.

`x0`
: Initial log populations. Any shape; each element is a lane.

`t_end`
: End time, positive. Raising it lengthens every block.

`blocks`
: Number of recorded blocks, at least 1. More blocks give more samples of the path.

`steps_per_block`
: Solver steps inside each block, at least 1. More steps reduce the discretisation error.

`seed`
: Seed of the random numbers; a fixed seed repeats the paths exactly.

`method`
: Integration scheme, see the options above.

## Returns

`stochastic_growth::Paths` with fields:

| Field | Type | Meaning |
|---|---|---|
| `x` | `Series` | Samples of the log population, shape `[blocks + 1, lanes...]`; row `i` is time `i * block_time`. |
| `block_time` | `double` | Time between rows, `t_end / blocks`. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `blocks` or `steps_per_block` is below 1 or `t_end` is not positive.

## Practical Examples

### Example 1

Density-independent growth: the log population after 2 time units is normal with mean `ln n0 + (r - s^2/2) T` and standard deviation `s sqrt(T)`.

<!-- example: natsci/reference/stochastic_growth/simulate_1.cpp -->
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
  const auto last = path.x.select(0, 4);
  out.writeln("shape =", path.x.sizes(), " block_time =", path.block_time);
  out.writeln("mean of ln N =", last.mean().item<double>(), " theory", std::log(10.0) + sg::stochastic_growth_rate(r, s) * horizon);
  out.writeln("sd of ln N   =", last.std().item<double>(), " theory", s * std::sqrt(horizon));
}
```

Output

```text
shape = [5, 20000]  block_time = 0.5000
mean of ln N = 2.8504  theory 2.8526
sd of ln N   = 0.7074  theory 0.7071
```
<!-- /example -->

### Example 2

The stochastic logistic model through `stochastic_growth::Logistic`: after a long run the density settles into a stationary law with the mean `K (1 - s^2 / (2 r))`.

<!-- example: natsci/reference/stochastic_growth/simulate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const sg::Logistic model{.r = 1.0, .k = 100.0, .s = 0.5};
  const auto x0 = pluss::series::full({20000}, std::log(80.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(model.drift(), model.diffusion(), x0, 25.0, 5, 500, 5);
  const auto n = path.x.select(0, 5).exp();
  out.writeln("persistent =", model.persistent());
  out.writeln("simulated mean =", n.mean().item<double>(), " theory", model.mean());
  out.writeln("simulated var  =", n.var().item<double>(), " theory", model.variance());
}
```

Output

```text
persistent = true
simulated mean = 87.847  theory 87.500
simulated var  = 1116.628  theory 1093.750
```
<!-- /example -->

### Example 3

The seed and the scheme: the same seed repeats the paths exactly, a different seed changes them, and Milstein agrees with Euler-Maruyama for constant noise.

<!-- example: natsci/reference/stochastic_growth/simulate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double r = 0.4, s = 0.5, horizon = 2.0;
  const auto drift = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(r - 0.5 * s * s); };
  const auto diffusion = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(s); };
  const auto x0 = pluss::series::full({20000}, std::log(10.0), pluss::ScalarType::Float64);
  const auto a = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3).x;
  const auto b = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3).x;
  const auto c = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 4).x;
  const auto m = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3, pluss::subsp::math::sde::SdeMethod::Milstein).x;
  out.writeln("same seed, max difference      =", a.sub(b).abs().amax().item<double>());
  out.writeln("other seed, max difference     =", a.sub(c).abs().amax().item<double>());
  out.writeln("Milstein, max difference       =", a.sub(m).abs().amax().item<double>());
}
```

Output

```text
same seed, max difference      = 0.00e+00
other seed, max difference     = 4.57e+00
Milstein, max difference       = 0.00e+00
```
<!-- /example -->

### Example 4

Invalid input is reported as `pluss::Error`: zero blocks.

<!-- example: natsci/reference/stochastic_growth/simulate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto drift = [](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0); };
  try {
    sg::simulate(drift, drift, pluss::make_series({0.0}), 1.0, 0, 8);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: stochastic_growth::simulate: need blocks, steps_per_block >= 1 and t_end > 0
```
<!-- /example -->

## See Also

- [`sg::crossing_probability`](crossing_probability.md) turns the recorded paths into a first-passage probability.
- [`sg::stochastic_growth_rate`](stochastic_growth_rate.md) is the drift of the density-independent case.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lognormal_variance.html">
    <span class="label">Previous</span>
    <span class="title">lognormal_variance</span>
  </a>
  <a class="next-link" href="crossing_probability.html">
    <span class="label">Next</span>
    <span class="title">crossing_probability</span>
  </a>
</div>
<!-- apiref:nav:end -->
