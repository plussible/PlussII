# `par::nicholson_bailey`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of the Nicholson-Bailey host-parasitoid model.

## Signature

```cpp
pluss::Series par::nicholson_bailey(
    const pluss::Series& state,
    const Coeff& lambda,
    const Coeff& a,
    const Coeff& c);
```

## What It Does

Hosts reproduce at rate `lambda` and are attacked at random by parasitoids at search rate `a`; the fraction escaping is `exp(-a P)`. Each host that is parasitised yields `c` parasitoids:

```{math}
H' = \lambda H e^{-aP}, \qquad P' = c H \left(1 - e^{-aP}\right).
```

The interior equilibrium of this model is always unstable (oscillations that grow), which is the classic reason to add density dependence ([`par::beddington`](beddington.md)) or aggregation ([`par::negative_binomial`](negative_binomial.md)). Call it once for a step or repeatedly to run a trajectory.

## Parameters

`state`
: Hosts and parasitoids `[..., 2]`, the last axis `(H, P)`; leading axes are lanes.

`lambda`
: Host growth per generation in the absence of parasitoids. A number or a lane `Series`. Raising it raises the equilibrium parasitoid density.

`a`
: Search rate (area of discovery). Raising it lowers the host equilibrium.

`c`
: Parasitoids produced per parasitised host.

## Returns

A `Series` shaped like `state`: `(H', P')`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the last axis of `state` is not of size 2.

## Practical Examples

### Example 1

One step from `H = 100, P = 10` with `lambda = 2, a = 0.05, c = 1`.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto next = par::nicholson_bailey(pluss::make_series({100.0, 10.0}), 2.0, 0.05, 1.0);
  out.writeln("next =", next.items<double>());
  out.writeln("exact =", std::vector<double>{200.0 * std::exp(-0.5), 100.0 * (1.0 - std::exp(-0.5))});
}
```

Output

```text
next = [121.306132, 39.346934]
exact = [121.306132, 39.346934]
```
<!-- /example -->

### Example 2

Growing oscillations: twelve generations from near the equilibrium. The deviation from the fixed point grows every cycle.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto eq = par::nicholson_bailey_equilibrium(2.0, 0.05, 1.0, pluss::make_series({0.0}).sum());
  auto x = eq.mul(1.01);
  for (int t = 0; t <= 12; ++t) {
    if (t % 3 == 0)
      out.writeln("generation", t, " distance from equilibrium =", x.sub(eq).square().sum().sqrt().item<double>());
    x = par::nicholson_bailey(x, 2.0, 0.05, 1.0);
  }
}
```

Output

```text
generation 0  distance from equilibrium = 0.3100
generation 3  distance from equilibrium = 0.5215
generation 6  distance from equilibrium = 0.5798
generation 9  distance from equilibrium = 1.0056
generation 12  distance from equilibrium = 2.2411
```
<!-- /example -->

### Example 3

Lanes: three search rates at once. Raising `a` lowers the host density after one step.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto state = pluss::make_series({100.0, 10.0}).unsqueeze(0).expand({3, 2});
  const auto a = pluss::make_series({0.01, 0.05, 0.1});
  out.writeln("hosts and parasitoids per lane:");
  const auto next = par::nicholson_bailey(state, 2.0, a, 1.0);
  for (int i = 0; i < 3; ++i)
    out.writeln(next.select(0, i).items<double>());
}
```

Output

```text
hosts and parasitoids per lane:
[180.9675, 9.5163]
[121.3061, 39.3469]
[73.5759, 63.2121]
```
<!-- /example -->

### Example 4

A state that is not a (host, parasitoid) pair is rejected.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    par::nicholson_bailey(pluss::make_series({100.0, 10.0, 5.0}), 2.0, 0.05, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: parasitoid::nicholson_bailey: state (hosts, parasitoids) must have 2 species on its last axis
```
<!-- /example -->

## See Also

- [`par::nicholson_bailey_equilibrium`](nicholson_bailey_equilibrium.md) is the fixed point.
- [`par::jacobian`](jacobian.md) and [`par::spectral_radius`](spectral_radius.md) test its stability.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="beddington.html">
    <span class="label">Next</span>
    <span class="title">beddington</span>
  </a>
</div>
<!-- apiref:nav:end -->
