# `bd::transient`

[Back to Birth-death populations](../birth_death.md)

The distribution of the population size at time `t`, `p(t) = p(0) exp(Q t)`.

## Signature

```cpp
pluss::Series bd::transient(
    const pluss::Series& q,
    const pluss::Series& p0,
    double t);
```

## What It Does

Evolves a probability distribution over the sizes `0..N` through the matrix exponential of the generator. The mass at size 0 is the probability of extinction by time `t`. Use it for exact distributions, instead of simulating many runs.

## Parameters

`q`
: The generator from [`bd::generator`](generator.md), `[..., N + 1, N + 1]`.

`p0`
: Initial distribution `[..., N + 1]`. A point mass at size `n0` is a one-hot vector.

`t`
: Elapsed time, zero or more. `t = 0` returns `p0`.

## Returns

A `Series` shaped like `p0`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `t` is negative.

## Practical Examples

### Example 1

Five individuals each dying at rate 0.5: the size at time 1 is binomial with success probability `exp(-0.5)`.

<!-- example: natsci/reference/birth_death/transient_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto sizes = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..5
  const auto birth = sizes.mul(0.0);
  const auto death = sizes.mul(0.5);                                                       // each individual dies at rate 0.5
  const auto q = bd::generator(birth, death);
  const auto p0 = sizes.eq(5.0).to(pluss::ScalarType::Float64);
  const auto p = bd::transient(q, p0, 1.0);
  const auto coefficient = pluss::make_series({1.0, 5.0, 10.0, 10.0, 5.0, 1.0});
  const double alive = std::exp(-0.5);
  const auto exact = coefficient.mul(sizes.mul(std::log(alive)).exp()).mul(sizes.neg().add(5.0).mul(std::log(1.0 - alive)).exp());
  out.writeln("p     =", p.items<double>());
  out.writeln("exact =", exact.items<double>());
}
```

Output

```text
p     = [0.009431, 0.072689, 0.224098, 0.345446, 0.266251, 0.082085]
exact = [0.009431, 0.072689, 0.224098, 0.345446, 0.266251, 0.082085]
```
<!-- /example -->

### Example 2

The mean size follows `5 exp(-0.5 t)` and the mass at 0 is the extinction probability `(1 - exp(-0.5 t))^5`.

<!-- example: natsci/reference/birth_death/transient_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto sizes = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..5
  const auto birth = sizes.mul(0.0);
  const auto death = sizes.mul(0.5);                                                       // each individual dies at rate 0.5
  const auto q = bd::generator(birth, death);
  const auto p0 = sizes.eq(5.0).to(pluss::ScalarType::Float64);
  for (double t : {0.0, 1.0, 3.0, 8.0}) {
    const auto p = bd::transient(q, p0, t);
    out.writeln("t =", t, " mean =", p.mul(sizes).sum().item<double>(), " exact", 5.0 * std::exp(-0.5 * t), " P(extinct) =", p.select(0, 0).item<double>(), " exact", std::pow(1.0 - std::exp(-0.5 * t), 5.0));
  }
}
```

Output

```text
t = 0.000000  mean = 5.000000  exact 5.000000  P(extinct) = 0.000000  exact 0.000000
t = 1.000000  mean = 3.032653  exact 3.032653  P(extinct) = 0.009431  exact 0.009431
t = 3.000000  mean = 1.115651  exact 1.115651  P(extinct) = 0.282971  exact 0.282971
t = 8.000000  mean = 0.091578  exact 0.091578  P(extinct) = 0.911716  exact 0.911716
```
<!-- /example -->

### Example 3

A negative time is rejected.

<!-- example: natsci/reference/birth_death/transient_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto sizes = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..5
  const auto birth = sizes.mul(0.0);
  const auto death = sizes.mul(0.5);                                                       // each individual dies at rate 0.5
  const auto q = bd::generator(birth, death);
  try {
    bd::transient(q, sizes.eq(5.0).to(pluss::ScalarType::Float64), -1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: birth_death::transient: t must be non-negative
```
<!-- /example -->

## See Also

- [`bd::generator`](generator.md) builds `q`.
- [`bd::linear_extinction_probability`](linear_extinction_probability.md) is the closed form for the linear process.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="generator.html">
    <span class="label">Previous</span>
    <span class="title">generator</span>
  </a>
  <a class="next-link" href="mean_time_to_extinction.html">
    <span class="label">Next</span>
    <span class="title">mean_time_to_extinction</span>
  </a>
</div>
<!-- apiref:nav:end -->
