# `sg::lognormal_mean`

[Back to Stochastic growth](../stochastic_growth.md)

The mean density of density-independent stochastic growth, `n0 exp(r t)`.

## Signature

```cpp
pluss::Series sg::lognormal_mean(
    const pluss::Series& n0,
    double r,
    double t);
```

## What It Does

With `dN = r N dt + s N dW` the density at time `t` is lognormal. Its mean, `n0 exp(r t)`, grows at the full rate `r` whatever the noise `s`: the mean is carried by rare large values, while a typical population grows only at `r - s^2 / 2`. Call it for the expected density, and compare it with [`sg::stochastic_growth_rate`](stochastic_growth_rate.md) to see how far the mean is from the typical case.

## Parameters

`n0`
: Initial densities. Any shape; the result has the same shape.

`r`
: Per-capita growth rate (Ito). The mean grows exponentially in it.

`t`
: Elapsed time, zero or more.

## Returns

A `Series` shaped like `n0`.

## Errors

None are raised.

## Practical Examples

### Example 1

The expected density at four times for `n0 = 10`, `r = 0.4`.

<!-- example: natsci/reference/stochastic_growth/lognormal_mean_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0});
  for (double t : {0.0, 1.0, 2.0, 5.0})
    out.writeln("t =", t, " mean =", sg::lognormal_mean(n0, 0.4, t).items<double>());
}
```

Output

```text
t = 0.0000  mean = [10.0000]
t = 1.0000  mean = [14.9182]
t = 2.0000  mean = [22.2554]
t = 5.0000  mean = [73.8906]
```
<!-- /example -->

### Example 2

Several starting densities at once: the mean scales linearly with `n0`.

<!-- example: natsci/reference/stochastic_growth/lognormal_mean_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({1.0, 10.0, 100.0});
  out.writeln("n0   =", n0.items<double>());
  out.writeln("mean =", sg::lognormal_mean(n0, 0.4, 2.0).items<double>());
}
```

Output

```text
n0   = [1.0000, 10.0000, 100.0000]
mean = [2.2255, 22.2554, 222.5541]
```
<!-- /example -->

### Example 3

Against simulation: the average of `exp(x)` over 20000 simulated paths estimates the mean, and the theory lies within the sampling error.

<!-- example: natsci/reference/stochastic_growth/lognormal_mean_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const double r = 0.4, s = 0.5, horizon = 2.0;
  const auto drift = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(r - 0.5 * s * s); };
  const auto diffusion = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(s); };
  const auto x0 = pluss::series::full({20000}, std::log(10.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3);
  const auto n = path.x.select(0, 4).exp();
  out.writeln("simulated mean =", n.mean().item<double>(), " +/-", n.std().div(std::sqrt(20000.0)).item<double>());
  out.writeln("theory         =", sg::lognormal_mean(pluss::make_series({10.0}), r, horizon).items<double>());
}
```

Output

```text
simulated mean = 22.216  +/- 0.127
theory         = [22.255]
```
<!-- /example -->

## See Also

- [`sg::lognormal_variance`](lognormal_variance.md) is the spread around this mean.
- [`sg::stochastic_growth_rate`](stochastic_growth_rate.md) is the rate of a typical path.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stochastic_growth_rate.html">
    <span class="label">Previous</span>
    <span class="title">stochastic_growth_rate</span>
  </a>
  <a class="next-link" href="lognormal_variance.html">
    <span class="label">Next</span>
    <span class="title">lognormal_variance</span>
  </a>
</div>
<!-- apiref:nav:end -->
