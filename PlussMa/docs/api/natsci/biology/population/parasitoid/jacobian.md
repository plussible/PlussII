# `par::jacobian`

[Back to Host-parasitoid models](../parasitoid.md)

The Jacobian matrix of a two-species map at a state, by central differences.

## Signature

```cpp
pluss::Series par::jacobian(
    const std::function<pluss::Series(const pluss::Series&)>& map,
    const pluss::Series& state,
    double relative_step = 1e-6);
```

## What It Does

Differentiates a map `(H, P) -> (H', P')` numerically in each variable with a step proportional to the variable, and returns the matrix of partial derivatives. At a fixed point the eigenvalues of this matrix decide local stability: the point is stable when the modulus of every eigenvalue is below 1, see [`par::spectral_radius`](spectral_radius.md). Use it with any two-species map, not only the ones of this module.

## Parameters

`map`
: The map `state -> state`, acting on `[..., 2]`.

`state`
: Where to differentiate, `[..., 2]`.

`relative_step`
: The step as a fraction of each variable's size. The default balances truncation and rounding error; widen it for a noisy map.

## Returns

A `Series` `[..., 2, 2]`: entry `(i, j)` is the derivative of component `i` of the image with respect to component `j`.

## Errors

None are raised.

## Practical Examples

### Example 1

A linear map: the Jacobian is the matrix itself.

<!-- example: natsci/reference/parasitoid/jacobian_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto m = pluss::make_series({0.5, 0.2, -0.1, 0.9}).reshape({2, 2});
  const auto map = [&](const pluss::Series &x) { return x.unsqueeze(-2).matmul(m.transpose(0, 1)).squeeze(-2); };
  const auto j = par::jacobian(map, pluss::make_series({1.0, 2.0}));
  out.writeln("row 0 =", j.select(0, 0).items<double>(), " row 1 =", j.select(0, 1).items<double>());
}
```

Output

```text
row 0 = [0.500000, 0.200000]  row 1 = [-0.100000, 0.900000]
```
<!-- /example -->

### Example 2

The Nicholson-Bailey map at its fixed point has the closed-form Jacobian `[[1, -a H*], [c (1 - 1/lambda), c a H*/lambda]]`, which is compared entry by entry.

<!-- example: natsci/reference/parasitoid/jacobian_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double lambda = 2.0, a = 0.05, c = 1.0;
  const auto eq = par::nicholson_bailey_equilibrium(lambda, a, c, pluss::make_series({0.0}).sum());
  const auto map = [&](const pluss::Series &x) { return par::nicholson_bailey(x, lambda, a, c); };
  const auto j = par::jacobian(map, eq);
  const double hstar = eq.items<double>()[0];
  const auto exact = pluss::make_series({1.0, -a * hstar / 1.0, c * (1.0 - 1.0 / lambda), c * a * hstar / lambda}).reshape({2, 2});
  out.writeln("largest difference from the closed form =", j.sub(exact).abs().amax().item<double>());
}
```

Output

```text
largest difference from the closed form = 3.27e-11
```
<!-- /example -->

### Example 3

A batch of states gives a batch of matrices, here at three densities.

<!-- example: natsci/reference/parasitoid/jacobian_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto states = pluss::make_series({50.0, 5.0, 100.0, 10.0, 200.0, 20.0}).reshape({3, 2});
  const auto map = [&](const pluss::Series &x) { return par::nicholson_bailey(x, 2.0, 0.05, 1.0); };
  const auto j = par::jacobian(map, states);
  out.writeln("shape =", j.sizes());
  out.writeln("determinants =", j.select(1, 0).select(1, 0).mul(j.select(1, 1).select(1, 1)).sub(j.select(1, 0).select(1, 1).mul(j.select(1, 1).select(1, 0))).items<double>());
}
```

Output

```text
shape = [3, 2, 2]
determinants = [3.8940, 6.0653, 7.3576]
```
<!-- /example -->

## See Also

- [`par::spectral_radius`](spectral_radius.md) reduces it to a stability test.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="negative_binomial_equilibrium.html">
    <span class="label">Previous</span>
    <span class="title">negative_binomial_equilibrium</span>
  </a>
  <a class="next-link" href="spectral_radius.html">
    <span class="label">Next</span>
    <span class="title">spectral_radius</span>
  </a>
</div>
<!-- apiref:nav:end -->
