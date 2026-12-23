# `polymers::fh_binodal`

[Back to Polymers](../polymers.md)

The coexisting compositions of a polymer solution that has separated into two phases.

## Signature

```cpp
polymers::FloryHugginsPair polymers::fh_binodal(
    const pluss::Series& chi,
    const pluss::Series& n1,
    const pluss::Series& n2,
    int stages = 24,
    int newton_iterations = 40);
```

## What It Does

The compositions of the two liquid phases of a mixture of component 1 (chains of {math}`n_1` units) and component 2 (chains of {math}`n_2` units) with the Flory-Huggins interaction parameter {math}`\chi`, when {math}`\chi` is above its critical value {math}`\chi_c = (1/\sqrt{n_1} + 1/\sqrt{n_2})^2/2`. They are the volume fractions {math}`\phi` of component 2 at which both chemical potentials are equal in the two phases, for the free energy {math}`\Delta G/kT = (1-\phi)\ln(1-\phi)/n_1 + \phi\ln\phi/n_2 + \chi\phi(1-\phi)` per site. A mixture whose overall composition lies between the two separates into them. The coexisting pair is the double tangent of the free energy. It is bracketed by bisection on the logit of the composition (so a dilute phase of any smallness is resolved), then polished by Newton steps, for many lanes at once; a composition smaller than about {math}`10^{-308}` is returned as 0, and the other phase is still found. The two components may be exchanged: the result for `n1` and `n2` swapped is the mirror image, {math}`1-\phi`.

`polymers::FloryHugginsPair` with fields:

| Field | Type | Meaning |
|---|---|---|
| `low` | `pluss::Series` | The volume fraction of component 2 in the phase that is poor in it. |
| `high` | `pluss::Series` | The volume fraction of component 2 in the phase that is rich in it. |

## Parameters

`chi`
: The interaction parameter, a `Series` of any shape (one value per lane), above the critical value of each lane.

`n1`
: The chain length of component 1 in units of the lattice site, a `Series` that broadcasts with `chi`; 1 for a small molecule.

`n2`
: The chain length of component 2, a `Series` that broadcasts with `chi`.

`stages`
: The number of halvings in each of the bisections that bracket the coexisting compositions; the default 24 gives a start from which Newton's method converges for any chain lengths and any {math}`\chi`.

`newton_iterations`
: The Newton steps that polish the bracketed pair to rounding.

## Returns

A `polymers::FloryHugginsPair`, each field of the broadcast shape of the inputs.

## Errors

Raises no error of its own. For a {math}`\chi` at or below the critical value the two compositions are equal to the critical one.

## Practical Examples

### Example 1

A mixture of two small molecules ({math}`n_1 = n_2 = 1`, critical {math}`\chi_c = 2`) at {math}`\chi = 2.5` and 3: the phases are symmetric about one half and satisfy the exact relation {math}`\chi(2\phi - 1) = \ln[\phi/(1-\phi)]`.

<!-- example: natsci/reference/polymers/fh_binodal_1.cpp -->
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
  const auto chi = pluss::series::make({2.5, 3.0});
  const auto one = pluss::series::ones({2}, f64);
  const auto b = polymers::fh_binodal(chi, one, one);
  out.writeln("low =", flat(b.low), " high =", flat(b.high), " sum =", flat(b.low.add(b.high)));
  const auto residual = b.high.div(b.high.neg().add(1.0)).log().sub(chi.mul(b.high.mul(2.0).sub(1.0)));
  out.writeln("residual of the exact relation =", flat(residual));
}
```

Output

```text
low = [0.144794, 0.070720]  high = [0.855206, 0.929280]  sum = [1.000000, 1.000000]
residual of the exact relation = [0.000000, -0.000000]
```
<!-- /example -->

### Example 2

A polymer of 100 units in a solvent of one: the critical chi is {math}`(1 + 0.1)^2/2 = 0.605` and the polymer-poor phase is almost pure solvent. At each state the chemical potentials of the two phases are equal.

<!-- example: natsci/reference/polymers/fh_binodal_2.cpp -->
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
  const auto chi = pluss::series::make({0.65, 0.8, 1.0});
  const auto n1 = pluss::series::ones({3}, f64), n2 = pluss::series::full({3}, 100.0, f64);
  const auto b = polymers::fh_binodal(chi, n1, n2);
  const auto mu1 = [&](const pluss::Series &p) { return p.neg().add(1.0).log().add(p.mul(1.0 - 0.01)).add(chi.mul(p.square())); };
  const auto mu2 = [&](const pluss::Series &p) { return p.log().mul(0.01).add(p.neg().add(1.0).mul(0.01 - 1.0)).add(chi.mul(p.neg().add(1.0).square())); };
  out.writeln("low =", flat(b.low), " high =", flat(b.high));
  out.writeln("mu1 difference =", flat(mu1(b.high).sub(mu1(b.low))), " mu2 difference =", flat(mu2(b.high).sub(mu2(b.low))));
}
```

Output

```text
low = [0.009768, 0.000017, 0.000000]  high = [0.271968, 0.508412, 0.674925]
mu1 difference = [0.000000, 0.000000, 0.000000]  mu2 difference = [0.000000, -0.000000, -0.000000]
```
<!-- /example -->

### Example 3

The binodal lies outside the spinodal: the spinodal interaction parameter {math}`\chi_s(\phi) = (1/(n_1(1-\phi)) + 1/(n_2\phi))/2` is above the chi of the mixture at each coexisting composition, so the two phases themselves are stable and only the mixtures between them separate.

<!-- example: natsci/reference/polymers/fh_binodal_3.cpp -->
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
  const auto chi = pluss::series::make({0.65, 0.8, 1.0});
  const auto n1 = pluss::series::ones({3}, f64), n2 = pluss::series::full({3}, 100.0, f64);
  const auto b = polymers::fh_binodal(chi, n1, n2);
  const auto spinodal = [&](const pluss::Series &p) { return p.neg().add(1.0).reciprocal().add(p.mul(100.0).reciprocal()).mul(0.5); };
  out.writeln("chi =", flat(chi));
  out.writeln("chi_s at the low phase =", flat(spinodal(b.low)), " at the high phase =", flat(spinodal(b.high)));
}
```

Output

```text
chi = [0.6500, 0.8000, 1.0000]
chi_s at the low phase = [1.0168, 302.8707, 49124992.4957]  at the high phase = [0.7052, 1.0269, 1.5455]
```
<!-- /example -->

### Example 4

Longer chains separate more easily: at {math}`\chi = 1` the polymer-poor phase for chains of 10, 100 and 1000 units gets poorer, falling to {math}`3\times10^{-95}` for 1000 units, while the polymer-rich phase richens from 0.56 to 0.68.

<!-- example: natsci/reference/polymers/fh_binodal_4.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const auto chi = pluss::series::full({3}, 1.0, f64);
  const auto n1 = pluss::series::ones({3}, f64);
  const auto n2 = pluss::series::make({10.0, 100.0, 1000.0});
  const auto b = polymers::fh_binodal(chi, n1, n2);
  out.writeln("low =", flat(b.low), " high =", flat(b.high));
}
```

Output

```text
low = [4.279710e-02, 1.017812e-10, 3.152740e-95]  high = [5.600410e-01, 6.749252e-01, 6.829398e-01]
```
<!-- /example -->

### Example 5

Below the critical chi (0.605 for this pair), and at it, nothing separates: both compositions are the critical one, 1/11; above it they split.

<!-- example: natsci/reference/polymers/fh_binodal_5.cpp -->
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
  const auto chi = pluss::series::make({0.5, 0.605, 0.7});
  const auto n1 = pluss::series::ones({3}, f64), n2 = pluss::series::full({3}, 100.0, f64);
  const auto b = polymers::fh_binodal(chi, n1, n2);
  out.writeln("low =", flat(b.low), " high =", flat(b.high), " critical =", 1.0 / 11.0);
}
```

Output

```text
low = [0.090909, 0.090909, 0.001501]  high = [0.090909, 0.090909, 0.371363]  critical = 0.090909
```
<!-- /example -->

## See Also

- [`polymers::mayo_lewis`](mayo_lewis.md) and [`polymers::molecular_weights`](molecular_weights.md) for the other polymer-physics calls.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mayo_lewis.html">
    <span class="label">Previous</span>
    <span class="title">mayo_lewis</span>
  </a>
  <a class="next-link" href="wlc_force.html">
    <span class="label">Next</span>
    <span class="title">wlc_force</span>
  </a>
</div>
<!-- apiref:nav:end -->
