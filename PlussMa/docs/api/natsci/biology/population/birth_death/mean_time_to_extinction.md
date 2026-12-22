# `bd::mean_time_to_extinction`

[Back to Birth-death populations](../birth_death.md)

The expected time to extinction from every starting size.

## Signature

```cpp
pluss::Series bd::mean_time_to_extinction(
    const pluss::Series& q);
```

## What It Does

Solves the linear system `(-Q_T) tau = 1` on the transient sizes `1..N`: `tau_n` is the exact mean time until the population hits 0 starting from size `n`. Where the population is viable, the times are long for sizes in the bulk and nearly independent of the start, which is how persistence shows up.

## Parameters

`q`
: The generator from [`bd::generator`](generator.md), `[..., N + 1, N + 1]`, with an absorbing size 0 that every size can reach.

## Returns

A `Series` `[..., N]` of the mean times for `n = 1..N`.

## Errors

A generator that cannot reach extinction makes the system singular, and the solver reports a `pluss::Error`.

## Practical Examples

### Example 1

A pure death chain: the mean time from size `n` is the harmonic sum `(1 / 0.5) (1 + 1/2 + ... + 1/n)`.

<!-- example: natsci/reference/birth_death/mean_time_to_extinction_1.cpp -->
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
  const auto tau = bd::mean_time_to_extinction(q);
  const auto k = pluss::series::arange(1.0, 6.0, 1.0, pluss::ScalarType::Float64);
  out.writeln("tau   =", tau.items<double>());
  out.writeln("exact =", k.reciprocal().cumsum(0).div(0.5).items<double>());
}
```

Output

```text
tau   = [2.000000, 3.000000, 3.666667, 4.166667, 4.566667]
exact = [2.000000, 3.000000, 3.666667, 4.166667, 4.566667]
```
<!-- /example -->

### Example 2

A logistic chain with growth 1.5 and capacity 30: the time rises with the starting size and then levels off near 33, because a population in the bulk forgets where it started.

<!-- example: natsci/reference/birth_death/mean_time_to_extinction_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto sizes = pluss::series::arange(0.0, 31.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..30
  const auto birth = sizes.mul(sizes.div(30.0).neg().add(1.0)).mul(1.5);                   // 1.5 n (1 - n / 30); zero at 30
  const auto death = sizes;                                                                // per-capita death rate 1
  const auto q = bd::generator(birth, death);
  const auto tau = bd::mean_time_to_extinction(q);
  out.writeln("sizes 1, 5, 10, 20, 30 =", pluss::series::pile({tau.select(0, 0), tau.select(0, 4), tau.select(0, 9), tau.select(0, 19), tau.select(0, 29)}, 0).items<double>());
}
```

Output

```text
sizes 1, 5, 10, 20, 30 = [1.034e+01, 2.595e+01, 3.045e+01, 3.243e+01, 3.295e+01]
```
<!-- /example -->

### Example 3

Lanes: three birth rates, one chain each; extinction is quicker when births are weaker.

<!-- example: natsci/reference/birth_death/mean_time_to_extinction_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto sizes = pluss::series::arange(0.0, 21.0, 1.0, pluss::ScalarType::Float64);
  const auto rate = pluss::make_series({0.6, 0.9, 1.2}).reshape({3, 1});
  const auto birth = sizes.mul(sizes.div(20.0).neg().add(1.0)).mul(rate);
  const auto death = rate.mul(0.0).add(sizes);
  const auto tau = bd::mean_time_to_extinction(bd::generator(birth, death));
  out.writeln("shape =", tau.sizes());
  out.writeln("time from size 10 =", tau.select(1, 9).items<double>());
}
```

Output

```text
shape = [3, 20]
time from size 10 = [4.4387, 6.0240, 9.1758]
```
<!-- /example -->

## See Also

- [`bd::quasi_stationary`](quasi_stationary.md) gives the decay rate behind the long times.
- [`bd::ultimate_extinction`](ultimate_extinction.md) treats the branching case.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transient.html">
    <span class="label">Previous</span>
    <span class="title">transient</span>
  </a>
  <a class="next-link" href="quasi_stationary.html">
    <span class="label">Next</span>
    <span class="title">quasi_stationary</span>
  </a>
</div>
<!-- apiref:nav:end -->
