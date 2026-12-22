# `bd::quasi_stationary`

[Back to Birth-death populations](../birth_death.md)

The quasi-stationary distribution of a chain that is certain to go extinct, and its extinction rate.

## Signature

```cpp
bd::QuasiStationary bd::quasi_stationary(
    const pluss::Series& q,
    std::int64_t iterations = 400);
```

## What It Does

A viable population goes extinct eventually, but for a very long time its size fluctuates around a stable pattern, the quasi-stationary distribution: the distribution of the size conditional on not yet being extinct. It is the left eigenvector of the generator restricted to the sizes `1..N` with the eigenvalue of smallest magnitude, found by inverse iteration. That eigenvalue, `mu_1`, is the rate of extinction from the distribution; its reciprocal is the mean time to extinction from it.

## Parameters

`q`
: The generator `[..., N + 1, N + 1]`.

`iterations`
: Inverse iterations. The default 400 is ample unless the two smallest eigenvalues are close; raise it if the result still changes.

## Returns

A `bd::QuasiStationary` with fields:

| Field | Type | Meaning |
|---|---|---|
| `distribution` | `Series` | Distribution over sizes `1..N`, `[..., N]`, summing to 1. |
| `decay_rate` | `Series` | The extinction rate `mu_1` from the distribution, shape `[...]`. |

## Errors

None are raised.

## Practical Examples

### Example 1

The quasi-stationary distribution of the logistic chain peaks at size 9, next to the deterministic equilibrium 10, and the extinction rate is 0.036 per unit time.

<!-- example: natsci/reference/birth_death/quasi_stationary_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto sizes = pluss::series::arange(0.0, 31.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..30
  const auto birth = sizes.mul(sizes.div(30.0).neg().add(1.0)).mul(1.5);                   // 1.5 n (1 - n / 30); zero at 30
  const auto death = sizes;                                                                // per-capita death rate 1
  const auto q = bd::generator(birth, death);
  const auto qsd = bd::quasi_stationary(q);
  out.writeln("decay rate     =", qsd.decay_rate.item<double>());
  out.writeln("mean time      =", qsd.decay_rate.reciprocal().item<double>());
  out.writeln("sums to        =", qsd.distribution.sum().item<double>());
  out.writeln("mode (size)    =", qsd.distribution.argmax().add(1.0).item<double>());
}
```

Output

```text
decay rate     = 0.03604
mean time      = 27.74557
sums to        = 1.00000
mode (size)    = 9.00000
```
<!-- /example -->

### Example 2

It is an eigenvector: `Q_T^T x = -mu x` for the sizes `1..N`, here to rounding.

<!-- example: natsci/reference/birth_death/quasi_stationary_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto sizes = pluss::series::arange(0.0, 31.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..30
  const auto birth = sizes.mul(sizes.div(30.0).neg().add(1.0)).mul(1.5);                   // 1.5 n (1 - n / 30); zero at 30
  const auto death = sizes;                                                                // per-capita death rate 1
  const auto q = bd::generator(birth, death);
  const auto qsd = bd::quasi_stationary(q);
  const auto qt = q.slice(0, 1, 31, 1).slice(1, 1, 31, 1);
  const auto residual = qt.transpose(0, 1).matmul(qsd.distribution.unsqueeze(-1)).squeeze(-1).add(qsd.distribution.mul(qsd.decay_rate));
  out.writeln("max |Q_T^T x + mu x| =", residual.abs().amax().item<double>());
}
```

Output

```text
max |Q_T^T x + mu x| = 5.55e-16
```
<!-- /example -->

### Example 3

For a pure death chain the quasi-stationary distribution is concentrated at size 1 and the rate is the death rate of one individual.

<!-- example: natsci/reference/birth_death/quasi_stationary_3.cpp -->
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
  const auto qsd = bd::quasi_stationary(q);
  out.writeln("distribution =", qsd.distribution.items<double>());
  out.writeln("decay rate   =", qsd.decay_rate.item<double>(), " exact 0.5");
}
```

Output

```text
distribution = [1.000000, 0.000000, 0.000000, 0.000000, 0.000000]
decay rate   = 0.500000  exact 0.5
```
<!-- /example -->

## See Also

- [`bd::mean_time_to_extinction`](mean_time_to_extinction.md) gives times from each start; it is close to `1 / decay_rate` for sizes in the bulk.
- [`bd::transient`](transient.md) shows the conditional distribution settling.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mean_time_to_extinction.html">
    <span class="label">Previous</span>
    <span class="title">mean_time_to_extinction</span>
  </a>
  <a class="next-link" href="linear_extinction_probability.html">
    <span class="label">Next</span>
    <span class="title">linear_extinction_probability</span>
  </a>
</div>
<!-- apiref:nav:end -->
