# `par::beddington`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of a host-parasitoid model with density-dependent host growth.

## Signature

```cpp
pluss::Series par::beddington(
    const pluss::Series& state,
    const Coeff& r,
    const Coeff& k,
    const Coeff& a,
    const Coeff& c);
```

## What It Does

Replaces the density-independent growth of [`par::nicholson_bailey`](nicholson_bailey.md) by a Ricker form, so hosts limit themselves when parasitoids are absent:

```{math}
H' = H \exp\left(r\left(1 - \frac{H}{K}\right) - aP\right), \qquad P' = c H \left(1 - e^{-aP}\right).
```

Whether parasitoids persist, settle or cycle depends on `r`, `a` and `c`; for large `r` the host map itself oscillates.

## Parameters

`state`
: Hosts and parasitoids `[..., 2]`.

`r`
: Intrinsic host growth rate. Raising it destabilises.

`k`
: Host carrying capacity without parasitoids.

`a`
: Search rate.

`c`
: Parasitoids per parasitised host.

## Returns

A `Series` shaped like `state`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the last axis of `state` is not of size 2.

## Practical Examples

### Example 1

With no parasitoids the hosts follow the Ricker map: one step from `H = 50` with `r = 1, K = 100`.

<!-- example: natsci/reference/parasitoid/beddington_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto next = par::beddington(pluss::make_series({50.0, 0.0}), 1.0, 100.0, 0.05, 1.0);
  out.writeln("next =", next.items<double>());
  out.writeln("exact hosts =", 50.0 * std::exp(1.0 * (1.0 - 0.5)));
}
```

Output

```text
next = [82.436064, 0.000000]
exact hosts = 82.436064
```
<!-- /example -->

### Example 2

Outcomes depend on the parameters: with `r = 0.6, K = 100, a = 0.02` the parasitoids persist for `c = 2` and are lost for `c = 5`. Densities after 2000 and 2001 generations.

<!-- example: natsci/reference/parasitoid/beddington_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  for (double c : {2.0, 5.0}) {
    auto x = pluss::make_series({50.0, 5.0});
    for (int t = 0; t < 2000; ++t)
      x = par::beddington(x, 0.6, 100.0, 0.02, c);
    out.writeln("c =", c, " state at 2000 =", x.items<double>(), " at 2001 =", par::beddington(x, 0.6, 100.0, 0.02, c).items<double>());
  }
}
```

Output

```text
c = 2.0000  state at 2000 = [5.9959, 10.2206]  at 2001 = [8.5908, 2.2170]
c = 5.0000  state at 2000 = [100.0000, 0.0000]  at 2001 = [100.0000, 0.0000]
```
<!-- /example -->

### Example 3

Three growth rates at once, one generation each from the same state.

<!-- example: natsci/reference/parasitoid/beddington_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto state = pluss::make_series({50.0, 5.0}).unsqueeze(0).expand({3, 2});
  const auto next = par::beddington(state, pluss::make_series({0.5, 1.0, 2.0}), 100.0, 0.05, 1.0);
  for (int i = 0; i < 3; ++i)
    out.writeln(next.select(0, i).items<double>());
}
```

Output

```text
[50.0000, 11.0600]
[64.2013, 11.0600]
[105.8500, 11.0600]
```
<!-- /example -->

## See Also

- [`par::nicholson_bailey`](nicholson_bailey.md) is the model without density dependence.
- [`par::spectral_radius`](spectral_radius.md) tests stability.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nicholson_bailey.html">
    <span class="label">Previous</span>
    <span class="title">nicholson_bailey</span>
  </a>
  <a class="next-link" href="negative_binomial.html">
    <span class="label">Next</span>
    <span class="title">negative_binomial</span>
  </a>
</div>
<!-- apiref:nav:end -->
