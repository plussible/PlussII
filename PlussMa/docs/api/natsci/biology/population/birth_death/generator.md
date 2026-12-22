# `bd::generator`

[Back to Birth-death populations](../birth_death.md)

The generator matrix of a birth-death chain on the population sizes `0..N`.

## Signature

```cpp
pluss::Series bd::generator(
    const pluss::Series& birth,
    const pluss::Series& death);
```

## What It Does

A population of size `n` gains one individual at rate `b_n` and loses one at rate `d_n`. The generator `Q` collects these rates: `Q[n, n+1] = b_n`, `Q[n, n-1] = d_n` and `Q[n, n] = -(b_n + d_n)`, so each row sums to zero. Size 0 is absorbing (`d_0` should be 0) and the largest size must have `b_N = 0` to close the chain. Every other function of this family that takes a chain starts from this matrix.

## Parameters

`birth`
: Birth rates `b_n` for `n = 0..N`, shape `[..., N + 1]`. Raising `b_n` makes the population grow faster from size `n`.

`death`
: Death rates `d_n`, the same shape.

## Returns

A `Series` `Q` of shape `[..., N + 1, N + 1]`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `birth` and `death` differ in length.

## Practical Examples

### Example 1

A pure death chain of five individuals, each dying at rate 0.5: the generator is lower bidiagonal and its rows sum to zero.

<!-- example: natsci/reference/birth_death/generator_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto sizes = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..5
  const auto birth = sizes.mul(0.0);
  const auto death = sizes.mul(0.5);                                                       // each individual dies at rate 0.5
  const auto q = bd::generator(birth, death);
  for (int n = 0; n < 6; ++n)
    out.writeln("row", n, q.select(0, n).items<double>());
  out.writeln("row sums =", q.sum(-1, false).items<double>());
}
```

Output

```text
row 0 [0.00, 0.00, 0.00, 0.00, 0.00, 0.00]
row 1 [0.50, -0.50, 0.00, 0.00, 0.00, 0.00]
row 2 [0.00, 1.00, -1.00, 0.00, 0.00, 0.00]
row 3 [0.00, 0.00, 1.50, -1.50, 0.00, 0.00]
row 4 [0.00, 0.00, 0.00, 2.00, -2.00, 0.00]
row 5 [0.00, 0.00, 0.00, 0.00, 2.50, -2.50]
row sums = [0.00, 0.00, 0.00, 0.00, 0.00, 0.00]
```
<!-- /example -->

### Example 2

A chain with births: sizes 0 to 3 with `b = (0, 1, 1, 0)` and `d = (0, 0.5, 1, 1.5)`.

<!-- example: natsci/reference/birth_death/generator_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto q = bd::generator(pluss::make_series({0.0, 1.0, 1.0, 0.0}), pluss::make_series({0.0, 0.5, 1.0, 1.5}));
  for (int n = 0; n < 4; ++n)
    out.writeln("row", n, q.select(0, n).items<double>());
}
```

Output

```text
row 0 [0.00, 0.00, 0.00, 0.00]
row 1 [0.50, -1.50, 1.00, 0.00]
row 2 [0.00, 1.00, -2.00, 1.00]
row 3 [0.00, 0.00, 1.50, -1.50]
```
<!-- /example -->

### Example 3

Lanes: two parameter sets give two generators; mismatched lengths are rejected.

<!-- example: natsci/reference/birth_death/generator_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto birth = pluss::make_series({0.0, 1.0, 0.0,  0.0, 2.0, 0.0}).reshape({2, 3});
  const auto death = pluss::make_series({0.0, 0.5, 1.0,  0.0, 0.5, 1.0}).reshape({2, 3});
  const auto q = bd::generator(birth, death);
  out.writeln("shape =", q.sizes());
  out.writeln("lane 1, row 1 =", q.select(0, 1).select(0, 1).items<double>());
  try {
    bd::generator(birth, death.slice(-1, 0, 2, 1));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
shape = [2, 3, 3]
lane 1, row 1 = [0.50, -2.50, 2.00]
natsci: birth_death::generator: birth and death must have the same length
```
<!-- /example -->

## See Also

- [`bd::transient`](transient.md) evolves a distribution with `Q`.
- [`bd::mean_time_to_extinction`](mean_time_to_extinction.md) and [`bd::quasi_stationary`](quasi_stationary.md) analyse it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="transient.html">
    <span class="label">Next</span>
    <span class="title">transient</span>
  </a>
</div>
<!-- apiref:nav:end -->
