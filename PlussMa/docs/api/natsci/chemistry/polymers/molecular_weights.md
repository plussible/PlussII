# `polymers::molecular_weights`

[Back to Polymers](../polymers.md)

The average molar masses and the dispersity of a distribution of chain lengths.

## Signature

```cpp
polymers::MolecularWeights polymers::molecular_weights(
    const pluss::Series& x,
    const pluss::Series& n,
    const dynamics::Coeff& m0 = 1.0);
```

## What It Does

The averages of a number distribution {math}`n_x` over the degrees of polymerization {math}`x` (the number of repeat units in a chain): {math}`M_n = m_0\sum xn_x/\sum n_x`, {math}`M_w = m_0\sum x^2n_x/\sum xn_x`, {math}`M_z = m_0\sum x^3n_x/\sum x^2n_x`, with the repeat-unit mass {math}`m_0`. The dispersity {math}`M_w/M_n` is 1 when all chains are alike and grows as the distribution widens; a step-growth polymer in the most probable distribution has {math}`1 + p`, which tends to 2.

`polymers::MolecularWeights` with fields:

| Field | Type | Meaning |
|---|---|---|
| `mn` | `pluss::Series` | The number-average molar mass {math}`M_n`. |
| `mw` | `pluss::Series` | The weight-average molar mass {math}`M_w`. |
| `mz` | `pluss::Series` | The z-average molar mass {math}`M_z`. |
| `dispersity` | `pluss::Series` | The ratio {math}`M_w/M_n`. |

## Parameters

`x`
: The degrees of polymerization, a `Series` whose last axis lists the chain lengths, for instance `1, 2, ..., X`; it may be of shape `[X]` and be shared by all lanes.

`n`
: The number of chains of each length, a `Series` whose last axis has the same length as that of `x`; leading axes are lanes (separate distributions). It need not be normalised.

`m0`
: The mass of a repeat unit, in g/mol or any unit: a number, or a `Series` that gives one value per lane. The default of 1 gives the averages in repeat units.

## Returns

A `polymers::MolecularWeights` whose fields have the shape of `n` without its last axis.

## Errors

Raises no error of its own. A distribution with no chains gives values that are not numbers.

## Practical Examples

### Example 1

The most probable distribution at conversion p = 0.9, {math}`n_x = (1-p)p^{x-1}`: the averages are {math}`1/(1-p) = 10`, {math}`(1+p)/(1-p) = 19`, {math}`M_z = (1+4p+p^2)/((1+p)(1-p))` = 28.47 and the dispersity {math}`1+p = 1.9`.

<!-- example: natsci/reference/polymers/molecular_weights_1.cpp -->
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
  const auto x = pluss::series::arange(1, 801, 1, f64);
  const auto n = pluss::series::full({800}, 0.9, f64).pow(x.sub(1.0)).mul(0.1);
  const auto m = polymers::molecular_weights(x, n);
  out.writeln("Mn =", m.mn.item<double>(), " Mw =", m.mw.item<double>(), " Mz =", m.mz.item<double>(), " dispersity =", m.dispersity.item<double>());
}
```

Output

```text
Mn = 10.0000  Mw = 19.0000  Mz = 28.4737  dispersity = 1.9000
```
<!-- /example -->

### Example 2

A monodisperse sample of 50 repeat units of mass 104.15 g/mol: all three averages are 5207.5 g/mol and the dispersity is 1.

<!-- example: natsci/reference/polymers/molecular_weights_2.cpp -->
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
  const auto n = pluss::series::arange(1, 101, 1, f64).eq(50.0).to(f64);
  const auto m = polymers::molecular_weights(pluss::series::arange(1, 101, 1, f64), n, 104.15);
  out.writeln("Mn =", m.mn.item<double>(), " Mw =", m.mw.item<double>(), " Mz =", m.mz.item<double>(), " dispersity =", m.dispersity.item<double>());
}
```

Output

```text
Mn = 5207.5000  Mw = 5207.5000  Mz = 5207.5000  dispersity = 1.0000
```
<!-- /example -->

### Example 3

A living polymerization, whose chains have a Poisson distribution {math}`n_x = e^{-\nu}\nu^{x-1}/(x-1)!` with {math}`\nu = 50`: {math}`M_n = \nu + 1 = 51` and the dispersity {math}`1 + \nu/(1+\nu)^2 = 1.0192` is close to 1.

<!-- example: natsci/reference/polymers/molecular_weights_3.cpp -->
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
  const auto x = pluss::series::arange(1, 301, 1, f64);
  const double nu = 50.0;
  const auto n = x.sub(1.0).mul(std::log(nu)).sub(nu).sub(x.lgamma()).exp();
  const auto m = polymers::molecular_weights(x, n);
  out.writeln("Mn =", m.mn.item<double>(), " dispersity =", m.dispersity.item<double>(), " exact dispersity =", 1.0 + nu / ((1.0 + nu) * (1.0 + nu)));
}
```

Output

```text
Mn = 51.00000  dispersity = 1.01922  exact dispersity = 1.01922
```
<!-- /example -->

### Example 4

Three distributions in one call, with the conversion as a column: the dispersity is {math}`1+p` for each, and the number average is {math}`1/(1-p)`.

<!-- example: natsci/reference/polymers/molecular_weights_4.cpp -->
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
  const auto x = pluss::series::arange(1, 4001, 1, f64);
  const auto p = pluss::series::make({0.5, 0.9, 0.99}).reshape({3, 1});
  const auto n = p.neg().add(1.0).mul(p.pow(x.sub(1.0)));
  const auto m = polymers::molecular_weights(x, n);
  out.writeln("Mn =", flat(m.mn), " dispersity =", flat(m.dispersity));
}
```

Output

```text
Mn = [2.0000, 10.0000, 100.0000]  dispersity = [1.5000, 1.9000, 1.9900]
```
<!-- /example -->

## See Also

- [`step_growth::conversion_second_order`](../step_growth/conversion_second_order.md) gives the conversion that sets the most probable distribution.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="mayo_lewis.html">
    <span class="label">Next</span>
    <span class="title">mayo_lewis</span>
  </a>
</div>
<!-- apiref:nav:end -->
