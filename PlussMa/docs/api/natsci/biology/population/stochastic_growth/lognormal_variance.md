# `sg::lognormal_variance`

[Back to Stochastic growth](../stochastic_growth.md)

The variance of the density in density-independent stochastic growth.

## Signature

```cpp
pluss::Series sg::lognormal_variance(
    const pluss::Series& n0,
    double r,
    double s,
    double t);
```

## What It Does

The density at time `t` is lognormal with variance

```{math}
\operatorname{Var}\, N_t = n_0^2\, e^{2 r t}\left(e^{s^2 t} - 1\right).
```

It is zero without noise and grows quickly with `s^2 t`, so the spread eventually dwarfs the mean. Call it with [`sg::lognormal_mean`](lognormal_mean.md) to describe the distribution of the density.

## Parameters

`n0`
: Initial densities, any shape.

`r`
: Per-capita growth rate (Ito).

`s`
: Environmental standard deviation. The variance is zero at `s = 0` and grows with `s^2`.

`t`
: Elapsed time, zero or more.

## Returns

A `Series` shaped like `n0`.

## Errors

None are raised.

## Practical Examples

### Example 1

The variance grows with time and with noise; the coefficient of variation `sd / mean` is `sqrt(exp(s^2 t) - 1)`.

<!-- example: natsci/reference/stochastic_growth/lognormal_variance_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0});
  for (double t : {0.5, 1.0, 2.0, 4.0}) {
    const auto v = sg::lognormal_variance(n0, 0.4, 0.5, t);
    const auto m = sg::lognormal_mean(n0, 0.4, t);
    out.writeln("t =", t, " variance =", v.items<double>(), " sd / mean =", v.sqrt().div(m).items<double>());
  }
}
```

Output

```text
t = 0.5000  variance = [19.8634]  sd / mean = [0.3649]
t = 1.0000  variance = [63.2110]  sd / mean = [0.5329]
t = 2.0000  variance = [321.3137]  sd / mean = [0.8054]
t = 4.0000  variance = [4215.3801]  sd / mean = [1.3108]
```
<!-- /example -->

### Example 2

No noise, no spread: the variance is zero at `s = 0`.

<!-- example: natsci/reference/stochastic_growth/lognormal_variance_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0, 10.0, 10.0});
  out.writeln("variance =", sg::lognormal_variance(n0, 0.4, 0.0, 2.0).items<double>());
  out.writeln("with s = 0.5 =", sg::lognormal_variance(n0, 0.4, 0.5, 2.0).items<double>());
}
```

Output

```text
variance = [0.0000, 0.0000, 0.0000]
with s = 0.5 = [321.3137, 321.3137, 321.3137]
```
<!-- /example -->

### Example 3

Against simulation: the sample variance of `exp(x)` over 20000 paths.

<!-- example: natsci/reference/stochastic_growth/lognormal_variance_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const double r = 0.4, s = 0.5, horizon = 2.0;
  const auto drift = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(r - 0.5 * s * s); };
  const auto diffusion = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(s); };
  const auto x0 = pluss::series::full({20000}, std::log(10.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3);
  const auto n = path.x.select(0, 4).exp();
  out.writeln("simulated variance =", n.var().item<double>());
  out.writeln("theory             =", sg::lognormal_variance(pluss::make_series({10.0}), r, s, horizon).items<double>());
}
```

Output

```text
simulated variance = 323.10
theory             = [321.31]
```
<!-- /example -->

## See Also

- [`sg::lognormal_mean`](lognormal_mean.md) is the matching mean.
- [`sg::simulate`](simulate.md) estimates it by simulation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lognormal_mean.html">
    <span class="label">Previous</span>
    <span class="title">lognormal_mean</span>
  </a>
  <a class="next-link" href="simulate.html">
    <span class="label">Next</span>
    <span class="title">simulate</span>
  </a>
</div>
<!-- apiref:nav:end -->
