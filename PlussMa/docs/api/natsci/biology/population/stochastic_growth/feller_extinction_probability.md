# `sg::feller_extinction_probability`

[Back to Stochastic growth](../stochastic_growth.md)

The probability that a population with demographic noise has gone extinct by time `t`.

## Signature

```cpp
pluss::Series sg::feller_extinction_probability(
    const pluss::Series& n0,
    double r,
    double sigma_d2,
    double t);
```

## What It Does

With demographic noise the diffusion approximation `dN = r N dt + sqrt(sigma_d^2 N) dW` has the exact extinction probability

```{math}
P(N_t = 0) = \exp\!\left(-\frac{2 r N_0}{\sigma_d^2 \left(1 - e^{-r t}\right)}\right).
```

It rises with time to a limit: for `r > 0` the limit is `exp(-2 r n0 / sigma_d^2)`, so a large founder population is almost safe, and for `r < 0` it tends to 1. Call it for the risk of extinction by chance alone, with no environmental noise.

## Parameters

`n0`
: Initial population sizes, any shape; the probability falls steeply as `n0` grows.

`r`
: Per-capita growth rate (non-zero). A positive rate lowers the risk, a negative rate raises it towards 1.

`sigma_d2`
: Demographic variance `sigma_d^2` per individual per unit time, positive. A larger value raises the risk.

`t`
: Elapsed time, positive.

## Returns

A `Series` shaped like `n0` of probabilities in `[0, 1]`.

## Errors

None are raised. `r = 0` or `t = 0` divides by zero and gives non-finite values; use a non-zero rate and a positive time.

## Practical Examples

### Example 1

The extinction risk against the founder size at `r = 0.5`, `sigma_d^2 = 1`, at a long time: it falls exponentially and approaches `exp(-2 r n0 / sigma_d^2)`.

<!-- example: natsci/reference/stochastic_growth/feller_extinction_probability_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({1.0, 2.0, 5.0, 10.0});
  out.writeln("n0    =", n0.items<double>());
  out.writeln("P     =", sg::feller_extinction_probability(n0, 0.5, 1.0, 50.0).items<double>());
  out.writeln("limit =", n0.mul(-1.0).exp().items<double>());
}
```

Output

```text
n0    = [1.000000, 2.000000, 5.000000, 10.000000]
P     = [0.367879, 0.135335, 0.006738, 0.000045]
limit = [0.367879, 0.135335, 0.006738, 0.000045]
```
<!-- /example -->

### Example 2

The risk grows with time towards its limit: five times for a founder of three individuals, from 0.5 to 20.

<!-- example: natsci/reference/stochastic_growth/feller_extinction_probability_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({3.0});
  for (double t : {0.5, 1.0, 2.0, 5.0, 20.0})
    out.writeln("t =", t, " P =", sg::feller_extinction_probability(n0, 0.5, 1.0, t).items<double>());
}
```

Output

```text
t = 0.500000  P = [0.000001]
t = 1.000000  P = [0.000488]
t = 2.000000  P = [0.008687]
t = 5.000000  P = [0.038072]
t = 20.000000  P = [0.049780]
```
<!-- /example -->

### Example 3

A declining population (`r < 0`) goes extinct with probability tending to 1.

<!-- example: natsci/reference/stochastic_growth/feller_extinction_probability_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({3.0});
  for (double t : {1.0, 3.0, 10.0})
    out.writeln("t =", t, " P =", sg::feller_extinction_probability(n0, -0.3, 1.0, t).items<double>());
}
```

Output

```text
t = 1.000000  P = [0.005829]
t = 3.000000  P = [0.291355]
t = 10.000000  P = [0.909999]
```
<!-- /example -->

## See Also

- [`sg::stochastic_growth_rate`](stochastic_growth_rate.md) is the environmental-noise criterion.
- [`sg::lognormal_variance`](lognormal_variance.md) describes the spread under environmental noise.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="crossing_probability.html">
    <span class="label">Previous</span>
    <span class="title">crossing_probability</span>
  </a>
</div>
<!-- apiref:nav:end -->
