# `par::synchrony`

[Back to Host-parasitoid models](../parasitoid.md)

The spatial standard deviation of patch densities: zero when all patches agree.

## Signature

```cpp
pluss::Series par::synchrony(
    const pluss::Series& n);
```

## What It Does

The population standard deviation across the patches of a ring, `sqrt(mean((n_i - mean(n))^2))`, over the last axis. It is 0 when every patch has the same density and grows as patches drift apart, so it measures how synchronised a coupled-map lattice is.

## Parameters

`n`
: Patch densities `[..., m]`.

## Returns

A `Series` `[...]`: the spread of each lattice.

## Errors

None are raised.

## Practical Examples

### Example 1

Identical patches have spread 0; patches 0 and 2 have mean 1 and spread 1.

<!-- example: natsci/reference/parasitoid/synchrony_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln(par::synchrony(pluss::make_series({3.0, 3.0, 3.0, 3.0})).item<double>(), par::synchrony(pluss::make_series({0.0, 2.0})).item<double>());
}
```

Output

```text
0.000000 1.000000
```
<!-- /example -->

### Example 2

Dispersal removes spatial pattern: with no local growth, an alternating pattern `0.5 +/- 0.3` on 30 patches loses a factor `|1 - 2d|` of its spread each generation, so after 5 generations the spread is `0.3 |1 - 2d|^5`.

<!-- example: natsci/reference/parasitoid/synchrony_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto sign = pluss::series::arange(0.0, 30.0, 1.0, pluss::ScalarType::Float64).remainder(2.0).mul(2.0).sub(1.0);
  const auto start = sign.mul(0.3).add(0.5);
  for (double d : {0.0, 0.1, 0.25, 0.5}) {
    auto n = start;
    for (int t = 0; t < 5; ++t)
      n = par::ring_step([](const pluss::Series &x) { return x; }, n, d);
    out.writeln("d =", d, " spread =", par::synchrony(n).item<double>(), " exact", 0.3 * std::pow(std::abs(1.0 - 2.0 * d), 5));
  }
}
```

Output

```text
d = 0.000000  spread = 0.300000  exact 0.300000
d = 0.100000  spread = 0.098304  exact 0.098304
d = 0.250000  spread = 0.009375  exact 0.009375
d = 0.500000  spread = 0.000000  exact 0.000000
```
<!-- /example -->

### Example 3

Lanes: two lattices at once, one synchronised and one not.

<!-- example: natsci/reference/parasitoid/synchrony_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto lattices = pluss::make_series({0.4, 0.4, 0.4, 0.4,   0.1, 0.9, 0.2, 0.8}).reshape({2, 4});
  out.writeln("spread =", par::synchrony(lattices).items<double>());
}
```

Output

```text
spread = [0.000000, 0.353553]
```
<!-- /example -->

## See Also

- [`par::ring_step`](ring_step.md) advances the lattice.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ring_step.html">
    <span class="label">Previous</span>
    <span class="title">ring_step</span>
  </a>
</div>
<!-- apiref:nav:end -->
