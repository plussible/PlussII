# `step_growth::conversion_second_order`

[Back to Step-growth polymerization](../step_growth.md)

The conversion of a second-order step-growth polymerization over time.

## Signature

```cpp
pluss::Series step_growth::conversion_second_order(
    const pluss::Series& t,
    const dynamics::Coeff& k,
    const dynamics::Coeff& c0);
```

## What It Does

The fraction {math}`p` of the functional groups that have reacted at the time {math}`t` when equal amounts of two kinds of group join with a rate constant independent of chain length: {math}`dp/dt = kc_0(1-p)^2` gives {math}`p = kc_0t/(1 + kc_0t)`. The number-average degree of polymerization is {math}`X_n = 1/(1-p) = 1 + kc_0t`, which grows only linearly in time: a high molar mass needs a long time, or a conversion very close to 1.

## Parameters

`t`
: The times in s, a `Series` of any shape, not negative.

`k`
: The second-order rate constant of the reaction, in L/(mol s): a number, or a `Series` that gives one value per lane.

`c0`
: The initial concentration of either kind of group, in mol/L: a number, or a `Series` that gives one value per lane.

## Returns

The conversion between 0 and 1 as a `Series` of the broadcast shape.

## Errors

Raises no error of its own. A negative time gives a value that is not a conversion.

## Practical Examples

### Example 1

With {math}`k = 0.01` L/(mol s) and {math}`c_0 = 5` mol/L: the conversion at five times and the degree of polymerization {math}`1/(1-p)`, which equals {math}`1 + kc_0t`.

<!-- example: natsci/reference/step_growth/conversion_second_order_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace step_growth = pluss::subsp::natsci::chemistry::step_growth;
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
  const auto t = pluss::series::make({20.0, 100.0, 1000.0, 10000.0});
  const auto p = sg::conversion_second_order(t, 0.01, 5.0);
  out.writeln("p =", flat(p));
  out.writeln("1 / (1 - p) =", flat(p.neg().add(1.0).reciprocal()), " 1 + k c0 t =", flat(t.mul(0.05).add(1.0)));
}
```

Output

```text
p = [0.50000, 0.83333, 0.98039, 0.99800]
1 / (1 - p) = [2.00000, 6.00000, 51.00000, 501.00000]  1 + k c0 t = [2.00000, 6.00000, 51.00000, 501.00000]
```
<!-- /example -->

### Example 2

Against a numerical integration of {math}`dp/dt = kc_0(1-p)^2` to 100 s: the closed form and the integral agree.

<!-- example: natsci/reference/step_growth/conversion_second_order_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace step_growth = pluss::subsp::natsci::chemistry::step_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(8));
  const dynamics::RateFn rate = [](const pluss::Series &y) { return y.neg().add(1.0).square().mul(0.05); };
  const auto numeric = dynamics::simulate(rate, pluss::series::make({0.0}), 0.0, 100.0, 400);
  const auto closed = sg::conversion_second_order(pluss::series::make({100.0}), 0.01, 5.0);
  out.writeln("integrated =", flat(numeric)[0], " closed form =", flat(closed)[0]);
}
```

Output

```text
integrated = 0.83333333  closed form = 0.83333333
```
<!-- /example -->

### Example 3

The Carothers degree of polymerization 100 needs p = 0.99, which at {math}`kc_0 = 0.05` per s takes {math}`99/0.05 = 1980` s.

<!-- example: natsci/reference/step_growth/conversion_second_order_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace step_growth = pluss::subsp::natsci::chemistry::step_growth;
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
  const auto p = sg::conversion_second_order(pluss::series::make({1980.0}), 0.01, 5.0);
  out.writeln("p =", flat(p)[0], " X_n =", flat(p.neg().add(1.0).reciprocal())[0]);
}
```

Output

```text
p = 0.99000  X_n = 100.00000
```
<!-- /example -->

### Example 4

Several initial concentrations as a `Series`: a more dilute mixture reacts more slowly and reaches a lower conversion in the same time.

<!-- example: natsci/reference/step_growth/conversion_second_order_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace step_growth = pluss::subsp::natsci::chemistry::step_growth;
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
  const auto c0 = pluss::series::make({5.0, 1.0, 0.2});
  const auto t = pluss::series::full({3}, 100.0, f64);
  out.writeln("conversion at 100 s =", flat(sg::conversion_second_order(t, 0.01, c0)));
}
```

Output

```text
conversion at 100 s = [0.8333, 0.5000, 0.1667]
```
<!-- /example -->

## See Also

- [`step_growth::reversible_rates`](reversible_rates.md) adds the reverse reaction.
- [`polymers::molecular_weights`](../polymers/molecular_weights.md) gives the averages of the chain lengths at this conversion.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="reversible_rates.html">
    <span class="label">Next</span>
    <span class="title">reversible_rates</span>
  </a>
</div>
<!-- apiref:nav:end -->
