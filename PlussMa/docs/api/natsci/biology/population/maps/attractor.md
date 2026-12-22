# `maps::attractor`

[Back to Population maps](../maps.md)

Sample the long-run states of a population map after a burn-in.

## Signature

```cpp
pluss::Series maps::attractor(
    const maps::Map& f,
    const pluss::Series& x0,
    std::int64_t burn,
    std::int64_t keep);
```

## What It Does

Runs `f` for `burn` steps to discard the transient, then records the next `keep` consecutive states. The result gains a trailing axis of length `keep`, so each lane of a parameter sweep gives one column of a bifurcation diagram. A fixed point shows as `keep` equal values, a cycle as a repeating pattern, and chaos as a spread of values. The sample is the input of [`maps::detect_period`](detect_period.md).

## Parameters

`f`
: The map `x -> f(x)` as a callable taking and returning a `Series`, such as `[](const pluss::Series& x) { return maps::logistic(x, 3.2); }`. Every lane is advanced at once, so a `Series` coefficient inside `f` gives each lane its own parameter.

`x0`
: Initial states. Any shape.

`burn`
: Steps taken before recording, zero or more. Increase it when the orbit converges slowly, for example near a bifurcation.

`keep`
: Number of states recorded, at least 1. It sets the length of the trailing axis.

## Returns

A `Series` of shape `x0.sizes() + [keep]`; element `[..., j]` is the state at step `burn + j`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `keep` is not positive, or when `burn` is negative.

## Practical Examples

### Example 1

The attractor of the logistic map at `r = 3.2`: a two-cycle, so the recorded values alternate.

<!-- example: natsci/reference/maps/attractor_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto a = maps::attractor(f, pluss::make_series({0.3}), 500, 8);
  out.writeln("shape =", a.sizes());
  out.writeln("states =", a.select(0, 0).items<double>());
}
```

Output

```text
shape = [1, 8]
states = [0.799455, 0.513045, 0.799455, 0.513045, 0.799455, 0.513045, 0.799455, 0.513045]
```
<!-- /example -->

### Example 2

A sweep over four growth rates: one row per rate, showing a fixed point, a two-cycle, a four-cycle and chaos.

<!-- example: natsci/reference/maps/attractor_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.9});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto a = maps::attractor(f, r.mul(0.0).add(0.3), 1000, 8);
  for (int i = 0; i < 4; ++i)
    out.writeln("r =", r.select(0, i).item<double>(), " ", a.select(0, i).items<double>());
}
```

Output

```text
r = 2.8000   [0.6429, 0.6429, 0.6429, 0.6429, 0.6429, 0.6429, 0.6429, 0.6429]
r = 3.2000   [0.7995, 0.5130, 0.7995, 0.5130, 0.7995, 0.5130, 0.7995, 0.5130]
r = 3.5000   [0.3828, 0.8269, 0.5009, 0.8750, 0.3828, 0.8269, 0.5009, 0.8750]
r = 3.9000   [0.5918, 0.9421, 0.2127, 0.6531, 0.8836, 0.4012, 0.9370, 0.2304]
```
<!-- /example -->

### Example 3

The extent of the attractor along the trailing axis for a finer sweep: the lowest and highest recorded density against `r`.

<!-- example: natsci/reference/maps/attractor_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::series::linspace(2.5, 4.0, 7, pluss::ScalarType::Float64);
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto a = maps::attractor(f, r.mul(0.0).add(0.3), 1000, 200);
  out.writeln("r   =", r.items<double>());
  out.writeln("min =", a.amin(-1, false).items<double>());
  out.writeln("max =", a.amax(-1, false).items<double>());
}
```

Output

```text
r   = [2.5000, 2.7500, 3.0000, 3.2500, 3.5000, 3.7500, 4.0000]
min = [0.6000, 0.6364, 0.6593, 0.4953, 0.3828, 0.2197, 0.0000]
max = [0.6000, 0.6364, 0.6739, 0.8124, 0.8750, 0.9375, 1.0000]
```
<!-- /example -->

### Example 4

A sample length of zero is rejected.

<!-- example: natsci/reference/maps/attractor_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  try {
    maps::attractor(f, pluss::make_series({0.3}), 10, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: maps::attractor: keep must be positive
```
<!-- /example -->

## See Also

- [`maps::iterate`](iterate.md) returns a single state.
- [`maps::detect_period`](detect_period.md) reads the period off the sample.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="iterate.html">
    <span class="label">Previous</span>
    <span class="title">iterate</span>
  </a>
  <a class="next-link" href="lyapunov.html">
    <span class="label">Next</span>
    <span class="title">lyapunov</span>
  </a>
</div>
<!-- apiref:nav:end -->
