# `par::ring_step`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of a ring of coupled patches: local growth, then diffusive dispersal.

## Signature

```cpp
pluss::Series par::ring_step(
    const std::function<pluss::Series(const pluss::Series&)>& local,
    const pluss::Series& n,
    double dispersal);
```

## What It Does

Applies the local growth map `f` to every patch and then moves a fraction `dispersal` of each patch's population equally to its two neighbours on a ring: `n_i' = (1 - d) f(n_i) + d/2 (f(n_{i-1}) + f(n_{i+1}))`. Total population after growth is conserved by dispersal. Coupled-map lattices like this show synchrony, travelling patterns and spatial chaos; [`par::synchrony`](synchrony.md) measures how alike the patches are.

## Parameters

`local`
: The local growth map applied elementwise to the patch densities.

`n`
: Densities `[..., m]`, with the last axis the `m` patches around the ring.

`dispersal`
: Fraction `d` in `[0, 1]` that leaves each patch. 0 decouples the patches; 1 gives each patch the average of its neighbours.

## Returns

A `Series` shaped like `n`.

## Errors

None are raised.

## Practical Examples

### Example 1

With the identity as the local map the ring only diffuses: the total is conserved and a cosine pattern shrinks by the factor `1 - d + d cos(2 pi / m)` per step.

<!-- example: natsci/reference/parasitoid/ring_step_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const std::int64_t m = 16;
  const auto angle = pluss::series::arange(0.0, 1.0 * m, 1.0, pluss::ScalarType::Float64).mul(2.0 * std::numbers::pi / m);
  const auto n = angle.cos().add(2.0);
  const double d = 0.3;
  const auto next = par::ring_step([](const pluss::Series &x) { return x; }, n, d);
  out.writeln("total before and after =", n.sum().item<double>(), next.sum().item<double>());
  const double factor = 1.0 - d + d * std::cos(2.0 * std::numbers::pi / m);
  out.writeln("largest difference from the exact decay =", next.sub(angle.cos().mul(factor).add(2.0)).abs().amax().item<double>());
}
```

Output

```text
total before and after = 32.00000000 32.00000000
largest difference from the exact decay = 0.00000000
```
<!-- /example -->

### Example 2

A step with logistic growth `3.9 x (1 - x)`: a single raised patch spreads to its neighbours.

<!-- example: natsci/reference/parasitoid/ring_step_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto logistic = [](const pluss::Series &x) { return x.mul(x.neg().add(1.0)).mul(3.9); };
  auto n = pluss::series::full({9}, 0.5, pluss::ScalarType::Float64);
  n = pluss::series::where(pluss::series::arange(0.0, 9.0, 1.0, pluss::ScalarType::Float64).eq(4.0), n.mul(0.0).add(0.8), n);
  out.writeln("before =", n.items<double>());
  out.writeln("after  =", par::ring_step(logistic, n, 0.4).items<double>());
}
```

Output

```text
before = [0.5000, 0.5000, 0.5000, 0.5000, 0.8000, 0.5000, 0.5000, 0.5000, 0.5000]
after  = [0.9750, 0.9750, 0.9750, 0.9048, 0.7644, 0.9048, 0.9750, 0.9750, 0.9750]
```
<!-- /example -->

### Example 3

Lanes: the same ring with three dispersal rates, applying ring steps to a batch `[3, 9]` one dispersal at a time.

<!-- example: natsci/reference/parasitoid/ring_step_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto logistic = [](const pluss::Series &x) { return x.mul(x.neg().add(1.0)).mul(3.9); };
  const auto angle = pluss::series::arange(0.0, 9.0, 1.0, pluss::ScalarType::Float64).mul(2.0 * std::numbers::pi / 9.0);
  const auto n = angle.sin().mul(0.2).add(0.5);
  for (double d : {0.0, 0.2, 0.5})
    out.writeln("d =", d, " first patches =", par::ring_step(logistic, n, d).slice(0, 0, 4, 1).items<double>());
}
```

Output

```text
d = 0.0000  first patches = [0.9750, 0.9105, 0.8237, 0.8580]
d = 0.2000  first patches = [0.9621, 0.9083, 0.8358, 0.8644]
d = 0.5000  first patches = [0.9428, 0.9049, 0.8540, 0.8741]
```
<!-- /example -->

## See Also

- [`par::synchrony`](synchrony.md) measures the spatial spread.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="spectral_radius.html">
    <span class="label">Previous</span>
    <span class="title">spectral_radius</span>
  </a>
  <a class="next-link" href="synchrony.html">
    <span class="label">Next</span>
    <span class="title">synchrony</span>
  </a>
</div>
<!-- apiref:nav:end -->
