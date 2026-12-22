# `bd::linear_extinction_probability`

[Back to Birth-death populations](../birth_death.md)

The probability that a linear birth-death process has gone extinct by time `t`.

## Signature

```cpp
pluss::Series bd::linear_extinction_probability(
    const pluss::Series& n0,
    double birth,
    double death,
    const pluss::Series& t);
```

## What It Does

With per-capita rates `b` and `d`, each lineage dies out independently, so the extinction probability by time `t` is `alpha^n0` with

```{math}
\alpha = \frac{d\left(e^{(b-d)t} - 1\right)}{b\, e^{(b-d)t} - d},
```

and `alpha = b t / (1 + b t)` when `b = d`. For large `t` it tends to `min(1, (d/b)^n0)`. It agrees with the extinction mass of [`bd::transient`](transient.md) on a large truncated chain, at a tiny fraction of the cost.

## Parameters

`n0`
: Initial sizes, any shape.

`birth`
: Per-capita birth rate `b`, positive. A larger value lowers the risk.

`death`
: Per-capita death rate `d`, zero or more. A larger value raises it.

`t`
: Times, broadcast against `n0`.

## Returns

A `Series` of probabilities, broadcast from `n0` and `t`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) unless `birth > 0` and `death >= 0`.

## Practical Examples

### Example 1

The risk of a single founder over time, for `b = 1`, `d = 0.5`: it approaches `d / b = 0.5`.

<!-- example: natsci/reference/birth_death/linear_extinction_probability_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto t = pluss::make_series({0.5, 1.0, 2.0, 5.0, 20.0});
  const auto n0 = t.mul(0.0).add(1.0);
  out.writeln("t =", t.items<double>());
  out.writeln("P =", bd::linear_extinction_probability(n0, 1.0, 0.5, t).items<double>());
}
```

Output

```text
t = [0.500000, 1.000000, 2.000000, 5.000000, 20.000000]
P = [0.181133, 0.282367, 0.387300, 0.478600, 0.499989]
```
<!-- /example -->

### Example 2

Against the exact chain: a truncated chain of 250 sizes gives the same probability for one founder at `t = 2`.

<!-- example: natsci/reference/birth_death/linear_extinction_probability_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto sizes = pluss::series::arange(0.0, 251.0, 1.0, pluss::ScalarType::Float64);
  const auto birth = sizes.mul(1.0).mul(sizes.lt(250.0).to(pluss::ScalarType::Float64));
  const auto q = bd::generator(birth, sizes.mul(0.5));
  const auto p = bd::transient(q, sizes.eq(1.0).to(pluss::ScalarType::Float64), 2.0);
  out.writeln("closed form =", bd::linear_extinction_probability(pluss::make_series({1.0}), 1.0, 0.5, pluss::make_series({2.0})).items<double>());
  out.writeln("chain       =", p.select(0, 0).item<double>());
}
```

Output

```text
closed form = [0.3873001632]
chain       = 0.3873001632
```
<!-- /example -->

### Example 3

Equal rates (`b = d`) and a larger founder group: the risk is `(b t / (1 + b t))^n0`, and invalid rates are rejected.

<!-- example: natsci/reference/birth_death/linear_extinction_probability_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({1.0, 2.0, 5.0});
  const auto t = pluss::make_series({4.0, 4.0, 4.0});
  out.writeln("P =", bd::linear_extinction_probability(n0, 1.0, 1.0, t).items<double>(), " exact", n0.mul(0.0).add(0.8).pow(n0).items<double>());
  try {
    bd::linear_extinction_probability(n0, 0.0, 1.0, t);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
P = [0.800000, 0.640000, 0.327680]  exact [0.800000, 0.640000, 0.327680]
natsci: linear birth-death: need b > 0 and d >= 0
```
<!-- /example -->

## See Also

- [`bd::ultimate_extinction`](ultimate_extinction.md) is the limit for a branching process.
- [`bd::transient`](transient.md) computes the same probability from a chain.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="quasi_stationary.html">
    <span class="label">Previous</span>
    <span class="title">quasi_stationary</span>
  </a>
  <a class="next-link" href="ultimate_extinction.html">
    <span class="label">Next</span>
    <span class="title">ultimate_extinction</span>
  </a>
</div>
<!-- apiref:nav:end -->
