# `step_growth::reversible_rates`

[Back to Step-growth polymerization](../step_growth.md)

The rates of conversion and of condensate in a reversible step-growth polymerization.

## Signature

```cpp
dynamics::RateFn step_growth::reversible_rates(
    const dynamics::Coeff& k_forward,
    const dynamics::Coeff& k_eq,
    const dynamics::Coeff& c0,
    const dynamics::Coeff& removal = 0.0);
```

## What It Does

The right-hand side for a condensation {math}`A + B \rightleftharpoons C + W` of equal amounts of two groups that gives off a small molecule {math}`W` (water in a polyester), which may react back. The state is {math}`[p, w]`: the conversion and the concentration of the condensate. The rates are {math}`dp/dt = k c_0(1-p)^2 - (k/K)pw` and {math}`dw/dt = c_0\,dp/dt - \text{removal}\cdot w`. In a closed vessel (`removal` 0) the conversion stops at {math}`p = \sqrt K/(1+\sqrt K)`, a degree of polymerization of {math}`1+\sqrt K`; removing the condensate lets the conversion go on, as in the second-order law of [`step_growth::conversion_second_order`](conversion_second_order.md). The call returns a function to give to `dynamics::simulate` or to another integrator.

## Parameters

`k_forward`
: The rate constant {math}`k` of the forward reaction, in L/(mol s): a number, or a `Series` that gives one value per lane.

`k_eq`
: The equilibrium constant {math}`K = k/k_r`, dimensionless: a number, or a `Series` that gives one value per lane.

`c0`
: The initial concentration of either kind of group, in mol/L: a number, or a `Series` that gives one value per lane.

`removal`
: The rate constant of the removal of the condensate, in 1/s; 0 for a closed vessel, a large value for a vessel under vacuum: a number, or a `Series` that gives one value per lane.

## Returns

A `dynamics::RateFn`: a function from the state `[p, w]` (a `Series` whose last axis has 2 entries, with leading lane axes) to its rate of the same shape.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

A closed vessel with {math}`K = 4`, {math}`k = 0.05` and {math}`c_0 = 2`: the conversion settles at {math}`\sqrt K/(1+\sqrt K) = 2/3` and the condensate at {math}`c_0p = 4/3`.

<!-- example: natsci/reference/step_growth/reversible_rates_1.cpp -->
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
  const auto rate = sg::reversible_rates(0.05, 4.0, 2.0);
  const auto y = dynamics::simulate(rate, pluss::series::make({0.0, 0.0}), 0.0, 2000.0, 4000);
  out.writeln("p, w =", flat(y), " equilibrium p =", 2.0 / 3.0, " c0 p =", 4.0 / 3.0);
}
```

Output

```text
p, w = [0.66667, 1.33333]  equilibrium p = 0.66667  c0 p = 1.33333
```
<!-- /example -->

### Example 2

Condensate removed fast ({math}`\text{removal} = 20` per s, a rate the step of 0.1 s of the integration resolves): the conversion follows the irreversible second-order law, here 0.995 after 2000 s.

<!-- example: natsci/reference/step_growth/reversible_rates_2.cpp -->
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
  const auto rate = sg::reversible_rates(0.05, 4.0, 2.0, 20.0);
  const auto y = dynamics::simulate(rate, pluss::series::make({0.0, 0.0}), 0.0, 2000.0, 20000);
  out.writeln("p =", flat(y)[0], " irreversible p =", flat(sg::conversion_second_order(pluss::series::make({2000.0}), 0.05, 2.0))[0]);
}
```

Output

```text
p = 0.99502  irreversible p = 0.99502
```
<!-- /example -->

### Example 3

Three equilibrium constants as lanes, with a `Series` for `k_eq`: the conversion at equilibrium is {math}`\sqrt K/(1+\sqrt K)` and the degree of polymerization {math}`1+\sqrt K`.

<!-- example: natsci/reference/step_growth/reversible_rates_3.cpp -->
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
  const auto k_eq = pluss::series::make({1.0, 4.0, 100.0});
  const auto rate = sg::reversible_rates(0.05, k_eq, 2.0);
  const auto y0 = pluss::series::zeros({3, 2}, f64);
  const auto y = dynamics::simulate(rate, y0, 0.0, 5000.0, 10000);
  const auto p = y.select(1, 0);
  out.writeln("p =", flat(p), " expected =", flat(k_eq.sqrt().div(k_eq.sqrt().add(1.0))));
  out.writeln("X_n =", flat(p.neg().add(1.0).reciprocal()), " expected =", flat(k_eq.sqrt().add(1.0)));
}
```

Output

```text
p = [0.5000, 0.6667, 0.9091]  expected = [0.5000, 0.6667, 0.9091]
X_n = [2.0000, 3.0000, 11.0000]  expected = [2.0000, 3.0000, 11.0000]
```
<!-- /example -->

## See Also

- [`step_growth::conversion_second_order`](conversion_second_order.md) is the irreversible limit.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="conversion_second_order.html">
    <span class="label">Previous</span>
    <span class="title">conversion_second_order</span>
  </a>
  <a class="next-link" href="sol_gel.html">
    <span class="label">Next</span>
    <span class="title">sol_gel</span>
  </a>
</div>
<!-- apiref:nav:end -->
