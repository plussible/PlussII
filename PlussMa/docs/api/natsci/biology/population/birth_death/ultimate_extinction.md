# `bd::ultimate_extinction`

[Back to Birth-death populations](../birth_death.md)

The probability that a branching process started from one individual eventually dies out.

## Signature

```cpp
pluss::Series bd::ultimate_extinction(
    const pluss::Series& p,
    std::int64_t max_iterations = 100000,
    double tolerance = 1e-15);
```

## What It Does

In a Galton-Watson process each individual leaves `k` offspring with probability `p_k`, independently. The ultimate extinction probability is the smallest fixed point of the generating function `f(s) = sum p_k s^k`, found by iterating `q <- f(q)` from 0. It is 1 when the mean offspring number is at most 1, and below 1 otherwise. Multiply by itself `n0` times for `n0` founders.

## Parameters

`p`
: Offspring distribution `[..., M]`: `p[k]` is the probability of `k` children, `k = 0..M-1`, summing to 1.

`max_iterations`
: Cap on the iterations; near criticality the convergence is slow and a larger cap may be needed.

`tolerance`
: Stop when the iterate changes by less than this.

## Returns

A `Series` of shape `[...]`.

## Errors

None are raised; if the cap is reached the current iterate is returned.

## Practical Examples

### Example 1

Offspring `(0.25, 0.25, 0.5)`: the generating function equation `0.5 s^2 - 0.75 s + 0.25 = 0` has the roots 1 and 0.5, so the extinction probability is 0.5.

<!-- example: natsci/reference/birth_death/ultimate_extinction_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  out.writeln("q =", bd::ultimate_extinction(pluss::make_series({0.25, 0.25, 0.5})).item<double>(), " exact 0.5");
}
```

Output

```text
q = 0.50000000  exact 0.5
```
<!-- /example -->

### Example 2

Three offspring laws at once: subcritical, critical and supercritical (mean 0.8, 1 and 1.2).

<!-- example: natsci/reference/birth_death/ultimate_extinction_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto p = pluss::make_series({0.4, 0.4, 0.2,  0.3, 0.4, 0.3,  0.25, 0.3, 0.45}).reshape({3, 3});
  out.writeln("mean offspring =", p.mul(pluss::make_series({0.0, 1.0, 2.0})).sum(-1, false).items<double>());
  out.writeln("extinction     =", bd::ultimate_extinction(p).items<double>());
}
```

Output

```text
mean offspring = [0.800000, 1.000000, 1.200000]
extinction     = [1.000000, 1.000000, 0.555556]
```
<!-- /example -->

### Example 3

The cap on the iterations matters near criticality: a slightly supercritical law converges slowly.

<!-- example: natsci/reference/birth_death/ultimate_extinction_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto p = pluss::make_series({0.299, 0.4, 0.301});
  out.writeln("100 iterations    =", bd::ultimate_extinction(p, 100).item<double>());
  out.writeln("converged         =", bd::ultimate_extinction(p).item<double>());
  out.writeln("exact (299 / 301) =", 299.0 / 301.0);
}
```

Output

```text
100 iterations    = 0.965509
converged         = 0.993355
exact (299 / 301) = 0.993355
```
<!-- /example -->

## See Also

- [`bd::linear_extinction_probability`](linear_extinction_probability.md) is the continuous-time analogue.
- [`bd::mean_time_to_extinction`](mean_time_to_extinction.md) is for chains.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="linear_extinction_probability.html">
    <span class="label">Previous</span>
    <span class="title">linear_extinction_probability</span>
  </a>
  <a class="next-link" href="quasi_extinction_cdf.html">
    <span class="label">Next</span>
    <span class="title">quasi_extinction_cdf</span>
  </a>
</div>
<!-- apiref:nav:end -->
