# `par::negative_binomial_equilibrium`

[Back to Host-parasitoid models](../parasitoid.md)

The interior fixed point of the negative-binomial host-parasitoid model.

## Signature

```cpp
pluss::Series par::negative_binomial_equilibrium(
    const Coeff& lambda,
    const Coeff& a,
    const Coeff& c,
    const Coeff& k,
    const pluss::Series& like);
```

## What It Does

Setting the host growth factor to 1 gives `(1 + aP/k)^k = lambda`, so `P* = k (lambda^(1/k) - 1) / a`, and `H* = P* lambda / (c (lambda - 1))`. For large `k` it tends to the Nicholson-Bailey equilibrium.

## Parameters

`lambda`, `a`, `c`, `k`
: As in [`par::negative_binomial`](negative_binomial.md).

`like`
: A `Series` that carries the lane shape; only its shape is used.

## Returns

A `Series` `[..., 2]`: `(H*, P*)`.

## Errors

None are raised.

## Practical Examples

### Example 1

The fixed point for `k = 0.8`, and the map applied to it.

<!-- example: natsci/reference/parasitoid/negative_binomial_equilibrium_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto eq = par::negative_binomial_equilibrium(2.0, 0.05, 1.0, 0.8, pluss::make_series({0.0}).sum());
  out.writeln("equilibrium =", eq.items<double>());
  out.writeln("one step    =", par::negative_binomial(eq, 2.0, 0.05, 1.0, 0.8).items<double>());
}
```

Output

```text
equilibrium = [44.10925536, 22.05462768]
one step    = [44.10925536, 22.05462768]
```
<!-- /example -->

### Example 2

Large `k` recovers the Nicholson-Bailey equilibrium.

<!-- example: natsci/reference/parasitoid/negative_binomial_equilibrium_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto like = pluss::make_series({0.0}).sum();
  out.writeln("Nicholson-Bailey =", par::nicholson_bailey_equilibrium(2.0, 0.05, 1.0, like).items<double>());
  for (double k : {1.0, 10.0, 1000.0})
    out.writeln("k =", k, " =", par::negative_binomial_equilibrium(2.0, 0.05, 1.0, k, like).items<double>());
}
```

Output

```text
Nicholson-Bailey = [27.725887, 13.862944]
k = 1.000000  = [40.000000, 20.000000]
k = 10.000000  = [28.709385, 14.354693]
k = 1000.000000  = [27.735499, 13.867749]
```
<!-- /example -->

### Example 3

Clumping and stability: the dominant eigenvalue modulus at the fixed point for four values of `k`. It falls below 1 for strong aggregation.

<!-- example: natsci/reference/parasitoid/negative_binomial_equilibrium_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto like = pluss::make_series({0.0}).sum();
  for (double k : {0.3, 0.7, 1.5, 5.0}) {
    const auto eq = par::negative_binomial_equilibrium(2.0, 0.05, 1.0, k, like);
    const auto map = [&](const pluss::Series &x) { return par::negative_binomial(x, 2.0, 0.05, 1.0, k); };
    out.writeln("k =", k, " spectral radius =", par::spectral_radius(par::jacobian(map, eq)).item<double>());
  }
}
```

Output

```text
k = 0.3000  spectral radius = 0.7352
k = 0.7000  spectral radius = 0.9380
k = 1.5000  spectral radius = 1.0536
k = 5.0000  spectral radius = 1.1378
```
<!-- /example -->

## See Also

- [`par::negative_binomial`](negative_binomial.md) is the map.
- [`par::nicholson_bailey_equilibrium`](nicholson_bailey_equilibrium.md) is the limit of large `k`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nicholson_bailey_equilibrium.html">
    <span class="label">Previous</span>
    <span class="title">nicholson_bailey_equilibrium</span>
  </a>
  <a class="next-link" href="jacobian.html">
    <span class="label">Next</span>
    <span class="title">jacobian</span>
  </a>
</div>
<!-- apiref:nav:end -->
