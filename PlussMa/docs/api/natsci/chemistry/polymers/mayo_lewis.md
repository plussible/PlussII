# `polymers::mayo_lewis`

[Back to Polymers](../polymers.md)

The composition of the copolymer formed from a given monomer feed.

## Signature

```cpp
pluss::Series polymers::mayo_lewis(
    const pluss::Series& f1,
    const dynamics::Coeff& r1,
    const dynamics::Coeff& r2);
```

## What It Does

The mole fraction {math}`F_1` of monomer 1 in the copolymer that forms at the instant when the feed holds the fraction {math}`f_1` of monomer 1: {math}`F_1 = (r_1f_1^2 + f_1f_2)/(r_1f_1^2 + 2f_1f_2 + r_2f_2^2)`, with {math}`f_2 = 1-f_1`. The reactivity ratio {math}`r_i` is the rate constant of a chain ending in monomer {math}`i` adding the same monomer divided by the one for adding the other. With {math}`r_1 = r_2 = 1` the copolymer has the composition of the feed; with both ratios zero the units alternate and {math}`F_1 = 1/2`; with both below 1 there is an azeotropic feed where {math}`F_1 = f_1` at {math}`f_1 = (1-r_2)/(2-r_1-r_2)`. The composition is the instantaneous one: as the feed is used up it drifts.

## Parameters

`f1`
: The mole fraction of monomer 1 in the feed, a `Series` of any shape with values between 0 and 1.

`r1`
: The reactivity ratio of monomer 1: a number, or a `Series` that gives one value per lane.

`r2`
: The reactivity ratio of monomer 2: a number, or a `Series` that gives one value per lane.

## Returns

The mole fraction of monomer 1 in the copolymer as a `Series` of the broadcast shape.

## Errors

Raises no error of its own. At {math}`f_1 = 0` and {math}`f_1 = 1` the result is 0 and 1.

## Practical Examples

### Example 1

Reactivity ratios 0.5 and 0.3 give an azeotropic feed at {math}`f_1 = 0.7/1.2 = 0.5833`: the copolymer there has the composition of the feed; below it the copolymer is richer in monomer 1 than the feed, and above it poorer.

<!-- example: natsci/reference/polymers/mayo_lewis_1.cpp -->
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
  const auto f1 = pluss::series::make({0.2, 0.4, 0.58333333, 0.8, 0.95});
  out.writeln("F1 =", flat(polymers::mayo_lewis(f1, 0.5, 0.3)));
  out.writeln("f1 =", flat(f1));
}
```

Output

```text
F1 = [0.3383, 0.4790, 0.5833, 0.7362, 0.9118]
f1 = [0.2000, 0.4000, 0.5833, 0.8000, 0.9500]
```
<!-- /example -->

### Example 2

Ideal copolymerization ({math}`r_1 = r_2 = 1`) copies the feed, and strict alternation ({math}`r_1 = r_2 = 0`) gives one half whatever the feed.

<!-- example: natsci/reference/polymers/mayo_lewis_2.cpp -->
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
  const auto f1 = pluss::series::make({0.1, 0.5, 0.9});
  out.writeln("ideal       F1 =", flat(polymers::mayo_lewis(f1, 1.0, 1.0)));
  out.writeln("alternating F1 =", flat(polymers::mayo_lewis(f1, 0.0, 0.0)));
}
```

Output

```text
ideal       F1 = [0.1000, 0.5000, 0.9000]
alternating F1 = [0.5000, 0.5000, 0.5000]
```
<!-- /example -->

### Example 3

An independent form: the ratio of the two units in the polymer is {math}`(M_1/M_2)(r_1M_1 + M_2)/(M_1 + r_2M_2)`; its share of the total is the same {math}`F_1`.

<!-- example: natsci/reference/polymers/mayo_lewis_3.cpp -->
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
  const auto f1 = pluss::series::make({0.1, 0.3, 0.5, 0.7, 0.9});
  const auto f2 = f1.neg().add(1.0);
  const double r1 = 0.52, r2 = 0.46;
  const auto ratio = f1.div(f2).mul(f1.mul(r1).add(f2)).div(f1.add(f2.mul(r2)));
  out.writeln("Mayo-Lewis =", flat(polymers::mayo_lewis(f1, r1, r2)));
  out.writeln("from the ratio =", flat(ratio.div(ratio.add(1.0))));
}
```

Output

```text
Mayo-Lewis = [0.17067, 0.37099, 0.51007, 0.64898, 0.84384]
from the ratio = [0.17067, 0.37099, 0.51007, 0.64898, 0.84384]
```
<!-- /example -->

### Example 4

Several pairs of reactivity ratios at the same feed of one half, as `Series`: a monomer that adds itself more readily (a larger ratio) is more abundant in the polymer.

<!-- example: natsci/reference/polymers/mayo_lewis_4.cpp -->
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
  const auto f1 = pluss::series::full({4}, 0.5, f64);
  const auto r1 = pluss::series::make({0.2, 1.0, 3.0, 10.0});
  out.writeln("r1 =", flat(r1), " F1 =", flat(polymers::mayo_lewis(f1, r1, 1.0)));
}
```

Output

```text
r1 = [0.2000, 1.0000, 3.0000, 10.0000]  F1 = [0.3750, 0.5000, 0.6667, 0.8462]
```
<!-- /example -->

## See Also

- [`polymers::molecular_weights`](molecular_weights.md) for the chain lengths of the product.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="molecular_weights.html">
    <span class="label">Previous</span>
    <span class="title">molecular_weights</span>
  </a>
  <a class="next-link" href="fh_binodal.html">
    <span class="label">Next</span>
    <span class="title">fh_binodal</span>
  </a>
</div>
<!-- apiref:nav:end -->
