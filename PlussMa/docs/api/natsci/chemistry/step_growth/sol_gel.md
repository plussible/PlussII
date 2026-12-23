# `step_growth::sol_gel`

[Back to Step-growth polymerization](../step_growth.md)

The sol and gel fractions of a branched step-growth polymer.

## Signature

```cpp
step_growth::SolGel step_growth::sol_gel(
    const pluss::Series& pa,
    const pluss::Series& r,
    const dynamics::Coeff& f,
    const dynamics::Coeff& g,
    int iterations = 80);
```

## What It Does

The weight fractions of the sol (finite molecules, which dissolve) and of the gel (the network of infinite size) in the polymerization of {math}`f`-functional monomers A with {math}`g`-functional monomers B, from the theory of Flory and Stockmayer, for equal monomer masses. The conversion of the B groups is {math}`p_B = rp_A`, with {math}`r = N_A/N_B \le 1`. A network first appears at the critical conversion {math}`p_{A,c} = 1/\sqrt{r(f-1)(g-1)}`: below it the sol fraction is 1. Beyond it the probabilities {math}`F_A` and {math}`F_B` that a bond leads to a finite branch are the smallest roots of {math}`F_A = 1 - p_A + p_AF_B^{g-1}` and {math}`F_B = 1 - p_B + p_BF_A^{f-1}`, found by bisection in `iterations` halvings, and the sol fraction is {math}`(F_A^f + (f/(rg))F_B^g)/(1 + f/(rg))`.

`step_growth::SolGel` with fields:

| Field | Type | Meaning |
|---|---|---|
| `sol_fraction` | `pluss::Series` | The weight fraction of the sol; 1 below the gel point. |
| `gel_fraction` | `pluss::Series` | One minus the sol fraction. |
| `f_a` | `pluss::Series` | The probability {math}`F_A` that an A bond leads to a finite branch; 1 below the gel point. |
| `f_b` | `pluss::Series` | The probability {math}`F_B` for a B bond. |

## Parameters

`pa`
: The conversion of the A groups, a `Series` of any shape with values between 0 and 1.

`r`
: The ratio {math}`N_A/N_B` of the numbers of groups, a `Series` that broadcasts with `pa`, at most 1 so that {math}`p_B = rp_A` does not exceed 1.

`f`
: The functionality of the A monomer, at least 3 for a network to form: a number, or a `Series` that gives one value per lane.

`g`
: The functionality of the B monomer: a number, or a `Series` that gives one value per lane.

`iterations`
: The number of halvings of the bisection for the probabilities; 80 reaches rounding.

## Returns

A `step_growth::SolGel` whose fields have the broadcast shape.

## Errors

Raises no error of its own. A conversion above 1 or a ratio above 1 gives values without meaning.

## Practical Examples

### Example 1

A triol with a diol ({math}`f = 3`, {math}`g = 2`, equal numbers of groups): the gel point is at {math}`p_A = 1/\sqrt2 = 0.7071`. The sol fraction is 1 up to it and falls to zero at complete reaction.

<!-- example: natsci/reference/step_growth/sol_gel_1.cpp -->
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
  const auto pa = pluss::series::make({0.5, 0.7, 0.7072, 0.8, 0.9, 1.0});
  const auto r = pluss::series::ones({6}, f64);
  const auto s = sg::sol_gel(pa, r, 3.0, 2.0);
  out.writeln("sol =", flat(s.sol_fraction));
  out.writeln("gel =", flat(s.gel_fraction));
}
```

Output

```text
sol = [1.0000, 1.0000, 0.9985, 0.1944, 0.0186, 0.0000]
gel = [0.0000, 0.0000, 0.0015, 0.8056, 0.9814, 1.0000]
```
<!-- /example -->

### Example 2

At {math}`p_A = 0.9` the equations have a closed form: {math}`0.81F_A^2 - F_A + 0.19 = 0` and {math}`F_B = 0.1 + 0.9F_A^2`. The numbers computed from it agree with the library to rounding.

<!-- example: natsci/reference/step_growth/sol_gel_2.cpp -->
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
  const double fa = (1.0 - std::sqrt(1.0 - 4.0 * 0.81 * 0.19)) / 1.62;
  const double fb = 0.1 + 0.9 * fa * fa;
  const auto s = sg::sol_gel(pluss::series::make({0.9}), pluss::series::make({1.0}), 3.0, 2.0);
  out.writeln("F_A =", flat(s.f_a)[0], " exact", fa, " F_B =", flat(s.f_b)[0], " exact", fb);
  out.writeln("sol =", flat(s.sol_fraction)[0], " exact", (fa * fa * fa + 1.5 * fb * fb) / 2.5);
}
```

Output

```text
F_A = 0.23456790  exact 0.23456790  F_B = 0.14951989  exact 0.14951989
sol = 0.01857629  exact 0.01857629
```
<!-- /example -->

### Example 3

The gel point moves with the functionality and with the imbalance: it is at 0.7071 for {math}`f = 3, g = 2`, at {math}`1/\sqrt9 = 0.333` for {math}`f = g = 4`, and at 0.8165 when only 3/4 as many A groups as B groups are present ({math}`r = 0.75` gives 0.8165). At 2% beyond each critical conversion the sol fraction has already fallen to 0.79, 0.92 and 0.81.

<!-- example: natsci/reference/step_growth/sol_gel_3.cpp -->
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
  const auto f = pluss::series::make({3.0, 4.0, 3.0});
  const auto g = pluss::series::make({2.0, 4.0, 2.0});
  const auto r = pluss::series::make({1.0, 1.0, 0.75});
  const auto pc = r.mul(f.sub(1.0)).mul(g.sub(1.0)).rsqrt();
  const auto s = sg::sol_gel(pc.mul(1.02), r, f, g);
  out.writeln("critical conversion =", flat(pc));
  out.writeln("sol just beyond =", flat(s.sol_fraction));
}
```

Output

```text
critical conversion = [0.7071, 0.3333, 0.8165]
sol just beyond = [0.7916, 0.9234, 0.8097]
```
<!-- /example -->

### Example 4

A longer tail of conversions in one call: a batch of 100 conversions between 0.5 and 1 for a tetrafunctional monomer with a difunctional one ({math}`f = 4`, {math}`g = 2`); the sol fraction is monotone, and the count of conversions that have a gel is shown.

<!-- example: natsci/reference/step_growth/sol_gel_4.cpp -->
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
  const auto pa = pluss::series::arange(0, 101, 1, f64).mul(0.005).add(0.5);
  const auto s = sg::sol_gel(pa, pluss::series::ones({101}, f64), 4.0, 2.0);
  const auto gelled = s.gel_fraction.gt(1e-6).to(f64).sum();
  out.writeln("conversions with a gel =", flat(gelled)[0], " of 101; sol at the ends =", flat(s.sol_fraction.select(0, 0))[0], flat(s.sol_fraction.select(0, 100))[0]);
}
```

Output

```text
conversions with a gel = 85.0000  of 101; sol at the ends = 1.0000 0.0000
```
<!-- /example -->

## See Also

- [`polymers::molecular_weights`](../polymers/molecular_weights.md) for the averages of a distribution of finite molecules.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reversible_rates.html">
    <span class="label">Previous</span>
    <span class="title">reversible_rates</span>
  </a>
</div>
<!-- apiref:nav:end -->
