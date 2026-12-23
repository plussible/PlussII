# `polymers::wlc_force`

[Back to Polymers](../polymers.md)

The force that holds a worm-like chain at a given extension.

## Signature

```cpp
pluss::Series polymers::wlc_force(
    const pluss::Series& z,
    const dynamics::Coeff& persistence_length,
    const dynamics::Coeff& kt);
```

## What It Does

The force on a semi-flexible chain stretched to the fraction {math}`z` of its contour length, in the interpolation of Marko and Siggia, {math}`fP/k_BT = z + 1/(4(1-z)^2) - 1/4`. At small extension it is the linear spring {math}`f = 3k_BTz/(2P)`; as {math}`z \to 1` it diverges, because the last bit of the contour cannot be pulled out. It describes double-stranded DNA and other chains much longer than their persistence length {math}`P`. The force is in the unit of {math}`k_BT/P`.

## Parameters

`z`
: The extension, end-to-end distance over the contour length, a `Series` of any shape with values from 0 up to, but not including, 1.

`persistence_length`
: The persistence length {math}`P`: a number, or a `Series` that gives one value per lane.

`kt`
: The thermal energy {math}`k_BT`, in the unit of energy that makes the force come out as wanted (for example 4.11 pN nm at 298 K gives forces in pN when {math}`P` is in nm): a number, or a `Series` that gives one value per lane.

## Returns

The force as a `Series` of the broadcast shape.

## Errors

Raises no error of its own. At {math}`z = 1` the force is infinite.

## Practical Examples

### Example 1

Double-stranded DNA, with {math}`P = 50` nm and {math}`k_BT = 4.11` pN nm: the force is 0.103 pN at half extension, 2.1 pN at 90%, and 23 pN at 97%.

<!-- example: natsci/reference/polymers/wlc_force_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto z = pluss::series::make({0.1, 0.3, 0.5, 0.7, 0.9, 0.97});
  out.writeln("force (pN) =", flat(polymers::wlc_force(z, 50.0, 4.11)));
}
```

Output

```text
force (pN) = [0.013, 0.046, 0.103, 0.265, 2.108, 22.893]
```
<!-- /example -->

### Example 2

The small-extension limit is the linear spring {math}`f = 3k_BTz/(2P)`: the ratio of the two tends to 1.

<!-- example: natsci/reference/polymers/wlc_force_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto z = pluss::series::make({0.1, 0.01, 0.001});
  const auto f = polymers::wlc_force(z, 50.0, 4.11);
  out.writeln("f / (3 kT z / 2P) =", flat(f.div(z.mul(1.5 * 4.11 / 50.0))));
}
```

Output

```text
f / (3 kT z / 2P) = [1.057613, 1.005068, 1.000501]
```
<!-- /example -->

### Example 3

Near full extension the force is {math}`k_BT/(4P(1-z)^2)`: the product of the force and {math}`(1-z)^2` tends to {math}`k_BT/(4P) = 0.02055`.

<!-- example: natsci/reference/polymers/wlc_force_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto z = pluss::series::make({0.9, 0.99, 0.999});
  const auto f = polymers::wlc_force(z, 50.0, 4.11);
  out.writeln("f (1 - z)^2 =", flat(f.mul(z.neg().add(1.0).square())));
}
```

Output

```text
f (1 - z)^2 = [0.02108, 0.02056, 0.02055]
```
<!-- /example -->

### Example 4

Chains of different stiffness at the same extension, with the persistence length as a `Series`: the force is inversely proportional to {math}`P`.

<!-- example: natsci/reference/polymers/wlc_force_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto z = pluss::series::full({3}, 0.5, f64);
  const auto p = pluss::series::make({50.0, 5.0, 0.5});
  out.writeln("force (pN) =", flat(polymers::wlc_force(z, p, 4.11)));
}
```

Output

```text
force (pN) = [0.1028, 1.0275, 10.2750]
```
<!-- /example -->

### Example 5

A full extension gives an infinite force.

<!-- example: natsci/reference/polymers/wlc_force_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln("force at z = 1 =", flat(polymers::wlc_force(pluss::series::make({1.0}), 50.0, 4.11))[0]);
}
```

Output

```text
force at z = 1 = inf
```
<!-- /example -->

## See Also

- [`polymers::molecular_weights`](molecular_weights.md) for the chain-length distribution of a polymer.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fh_binodal.html">
    <span class="label">Previous</span>
    <span class="title">fh_binodal</span>
  </a>
</div>
<!-- apiref:nav:end -->
