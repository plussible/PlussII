# `par::negative_binomial`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of a host-parasitoid model with aggregated parasitoid attacks.

## Signature

```cpp
pluss::Series par::negative_binomial(
    const pluss::Series& state,
    const Coeff& lambda,
    const Coeff& a,
    const Coeff& c,
    const Coeff& k);
```

## What It Does

Parasitoids that cluster on some hosts leave others unattacked, so a negative binomial replaces the random-search escape fraction. With clumping parameter `k`:

```{math}
H' = \lambda H \left(1 + \frac{aP}{k}\right)^{-k}, \qquad P' = c H \left(1 - \left(1 + \frac{aP}{k}\right)^{-k}\right).
```

As `k` grows the escape fraction tends to `exp(-aP)` and the model becomes [`par::nicholson_bailey`](nicholson_bailey.md). Small `k` means strong aggregation, which stabilises the equilibrium.

## Parameters

`state`
: Hosts and parasitoids `[..., 2]`.

`lambda`
: Host growth per generation.

`a`
: Search rate.

`c`
: Parasitoids per parasitised host.

`k`
: Clumping parameter, positive. Small values mean strong aggregation.

## Returns

A `Series` shaped like `state`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the last axis of `state` is not of size 2.

## Practical Examples

### Example 1

One step, against the formula.

<!-- example: natsci/reference/parasitoid/negative_binomial_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double lambda = 2.0, a = 0.05, c = 1.0, k = 0.8;
  const auto next = par::negative_binomial(pluss::make_series({100.0, 10.0}), lambda, a, c, k);
  const double escape = std::pow(1.0 + a * 10.0 / k, -k);
  out.writeln("next =", next.items<double>());
  out.writeln("exact =", std::vector<double>{lambda * 100.0 * escape, c * 100.0 * (1.0 - escape)});
}
```

Output

```text
next = [135.627358, 32.186321]
exact = [135.627358, 32.186321]
```
<!-- /example -->

### Example 2

The limit of large `k`: the step approaches the Nicholson-Bailey step.

<!-- example: natsci/reference/parasitoid/negative_binomial_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto state = pluss::make_series({100.0, 10.0});
  out.writeln("Nicholson-Bailey =", par::nicholson_bailey(state, 2.0, 0.05, 1.0).items<double>());
  for (double k : {1.0, 10.0, 100.0, 10000.0})
    out.writeln("k =", k, " =", par::negative_binomial(state, 2.0, 0.05, 1.0, k).items<double>());
}
```

Output

```text
Nicholson-Bailey = [121.306132, 39.346934]
k = 1.000000  = [133.333333, 33.333333]
k = 10.000000  = [122.782651, 38.608675]
k = 100.000000  = [121.457355, 39.271322]
k = 10000.000000  = [121.307648, 39.346176]
```
<!-- /example -->

### Example 3

Stability against aggregation: a population started 0.1% from the equilibrium returns to it for a clumped model (`k = 0.5`) and moves away from it for an almost random one (`k = 50`). Relative distance from the equilibrium after 40 generations.

<!-- example: natsci/reference/parasitoid/negative_binomial_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  for (double k : {0.5, 50.0}) {
    const auto at = par::negative_binomial_equilibrium(2.0, 0.05, 1.0, k, pluss::make_series({0.0}).sum());
    auto x = at.mul(1.001);
    for (int t = 0; t < 40; ++t)
      x = par::negative_binomial(x, 2.0, 0.05, 1.0, k);
    out.writeln("k =", k, " relative distance from equilibrium after 40 generations =", x.sub(at).square().sum().sqrt().div(at.square().sum().sqrt()).item<double>());
  }
}
```

Output

```text
k = 0.5000  relative distance from equilibrium after 40 generations = 0.0000
k = 50.0000  relative distance from equilibrium after 40 generations = 0.7140
```
<!-- /example -->

## See Also

- [`par::negative_binomial_equilibrium`](negative_binomial_equilibrium.md) is the fixed point.
- [`par::nicholson_bailey`](nicholson_bailey.md) is the limit of large `k`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="beddington.html">
    <span class="label">Previous</span>
    <span class="title">beddington</span>
  </a>
  <a class="next-link" href="nicholson_bailey_equilibrium.html">
    <span class="label">Next</span>
    <span class="title">nicholson_bailey_equilibrium</span>
  </a>
</div>
<!-- apiref:nav:end -->
