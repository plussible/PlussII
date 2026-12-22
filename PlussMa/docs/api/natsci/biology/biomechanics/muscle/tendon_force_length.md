# `mus::tendon_force_length`

[Back to Hill-type muscle](../muscle.md)

The closed-form tendon force against its normalised length.

## Signature

```cpp
pluss::Series mus::tendon_force_length(
    const pluss::Series& norm_tendon_length,
    const Coeff& strain_at_one = 0.049);
```

## What It Does

The force in a tendon in units of the maximum isometric force, against its length over its slack length: an exponential, `0.2 (exp(k (l - 1)) - 1)` with `k = ln(6) / strain_at_one`, so the force is exactly 0 at the slack length and exactly 1 at the strain `strain_at_one`. [`ml::tendon_force_length`](../millard/tendon_force_length.md) is the smooth Bezier alternative.

## Parameters

`norm_tendon_length`
: Tendon length divided by slack length, any shape.

`strain_at_one`
: The strain at which the tendon carries the maximum isometric force. Larger values make the tendon more compliant.

## Returns

A `Series` shaped like `norm_tendon_length`.

## Errors

None are raised.

## Practical Examples

### Example 1

Exactly 0 at the slack length and exactly 1 at 4.9% strain.

<!-- example: natsci/reference/muscle/tendon_force_length_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto l = pluss::make_series({1.0, 1.02, 1.035, 1.049, 1.07});
  out.writeln("length =", l.items<double>());
  out.writeln("force  =", mus::tendon_force_length(l).items<double>());
}
```

Output

```text
length = [1.000000, 1.020000, 1.035000, 1.049000, 1.070000]
force  = [0.000000, 0.215569, 0.519204, 1.000000, 2.386275]
```
<!-- /example -->

### Example 2

A more compliant tendon: with strain 0.08 at unit force the same lengths carry less force.

<!-- example: natsci/reference/muscle/tendon_force_length_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto l = pluss::make_series({1.02, 1.049, 1.08});
  out.writeln("default   =", mus::tendon_force_length(l).items<double>());
  out.writeln("compliant =", mus::tendon_force_length(l, 0.08).items<double>());
}
```

Output

```text
default   = [0.215569, 1.000000, 3.528044]
compliant = [0.113017, 0.399305, 1.000000]
```
<!-- /example -->

### Example 3

Lanes: one strain per tendon, all stretched to 1.05.

<!-- example: natsci/reference/muscle/tendon_force_length_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto l = pluss::make_series({1.05, 1.05, 1.05});
  out.writeln("force =", mus::tendon_force_length(l, pluss::make_series({0.03, 0.049, 0.08})).items<double>());
}
```

Output

```text
force = [3.7623, 1.0447, 0.4129]
```
<!-- /example -->

## See Also

- [`mus::isometric_equilibrium`](isometric_equilibrium.md) balances this against the fibre force.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="force_velocity.html">
    <span class="label">Previous</span>
    <span class="title">force_velocity</span>
  </a>
  <a class="next-link" href="activation_rate.html">
    <span class="label">Next</span>
    <span class="title">activation_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
