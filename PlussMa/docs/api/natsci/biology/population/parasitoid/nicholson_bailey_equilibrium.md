# `par::nicholson_bailey_equilibrium`

[Back to Host-parasitoid models](../parasitoid.md)

The interior fixed point of the Nicholson-Bailey model.

## Signature

```cpp
pluss::Series par::nicholson_bailey_equilibrium(
    const Coeff& lambda,
    const Coeff& a,
    const Coeff& c,
    const pluss::Series& like);
```

## What It Does

Setting `H' = H` and `P' = P` gives `exp(-aP) = 1/lambda`, so `P* = ln(lambda) / a`, and `H* = P* lambda / (c (lambda - 1))`. The equilibrium exists for `lambda > 1`. It is unstable for every parameter value: use [`par::spectral_radius`](spectral_radius.md) with [`par::jacobian`](jacobian.md) to see the modulus of the dominant eigenvalue exceed 1.

## Parameters

`lambda`, `a`, `c`
: As in [`par::nicholson_bailey`](nicholson_bailey.md); numbers or `Series` of lane shape.

`like`
: A `Series` that carries the lane shape: a scalar for one parameter set, or a `Series` shaped like the lanes. Only its shape is used.

## Returns

A `Series` `[..., 2]`: `(H*, P*)`.

## Errors

None are raised; for `lambda <= 1` the values are not a valid equilibrium.

## Practical Examples

### Example 1

The fixed point for `lambda = 2, a = 0.05, c = 1`, and the map applied to it.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_equilibrium_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto eq = par::nicholson_bailey_equilibrium(2.0, 0.05, 1.0, pluss::make_series({0.0}).sum());
  out.writeln("equilibrium =", eq.items<double>());
  out.writeln("one step    =", par::nicholson_bailey(eq, 2.0, 0.05, 1.0).items<double>());
}
```

Output

```text
equilibrium = [27.72588722, 13.86294361]
one step    = [27.72588722, 13.86294361]
```
<!-- /example -->

### Example 2

Lanes: three host growth rates at once. The parasitoid density follows `ln(lambda) / a`.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_equilibrium_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto lambda = pluss::make_series({1.5, 2.0, 4.0});
  const auto eq = par::nicholson_bailey_equilibrium(lambda, 0.05, 1.0, lambda);
  out.writeln("shape =", eq.sizes());
  out.writeln("parasitoids =", eq.select(1, 1).items<double>(), " exact", lambda.log().div(0.05).items<double>());
}
```

Output

```text
shape = [3, 2]
parasitoids = [8.109302, 13.862944, 27.725887]  exact [8.109302, 13.862944, 27.725887]
```
<!-- /example -->

### Example 3

The equilibrium is unstable for every parameter set: the dominant eigenvalue modulus at the fixed point exceeds 1 for three host growth rates.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_equilibrium_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto like = pluss::make_series({0.0}).sum();
  for (double lambda : {1.1, 2.0, 5.0}) {
    const auto eq = par::nicholson_bailey_equilibrium(lambda, 0.05, 1.0, like);
    const auto map = [&](const pluss::Series &x) { return par::nicholson_bailey(x, lambda, 0.05, 1.0); };
    out.writeln("lambda =", lambda, " spectral radius =", par::spectral_radius(par::jacobian(map, eq)).item<double>());
  }
}
```

Output

```text
lambda = 1.1000  spectral radius = 1.0239
lambda = 2.0000  spectral radius = 1.1774
lambda = 5.0000  spectral radius = 1.4184
```
<!-- /example -->

## See Also

- [`par::nicholson_bailey`](nicholson_bailey.md) is the map it is a fixed point of.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="negative_binomial.html">
    <span class="label">Previous</span>
    <span class="title">negative_binomial</span>
  </a>
  <a class="next-link" href="negative_binomial_equilibrium.html">
    <span class="label">Next</span>
    <span class="title">negative_binomial_equilibrium</span>
  </a>
</div>
<!-- apiref:nav:end -->
