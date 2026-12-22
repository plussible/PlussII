# `ctl::coefficients`

[Back to Metabolic control analysis](../control.md)

The control coefficients of concentrations and fluxes over the reaction rates.

## Signature

```cpp
ctl::Coefficients ctl::coefficients(
    const pluss::Series& stoichiometry,
    const pluss::Series& elasticity,
    const pluss::Series& conservation = pluss::series::undefined());
```

## What It Does

Metabolic control analysis asks how much each reaction controls the steady state. The control coefficients answer it: the relative change of a steady-state concentration or flux per relative change of the rate of one reaction, with the others unchanged. They follow from the stoichiometry `N` and the elasticities `E`:

```{math}
N E\, C^S = -N, \qquad \Gamma C^S = 0, \qquad C^J = I + E\, C^S,
```

where `Gamma` holds the moiety conservation laws. The equations are solved through their normal equations with one step of refinement. The coefficients returned are unscaled; to scale them to relative changes multiply flux coefficients by `v_j / v_i` and concentration coefficients by `v_j / x_k`. In the scaled form the flux coefficients of a network sum to 1 and the concentration coefficients to 0 (the summation theorems).

`ctl::Coefficients` with fields:

| Field | Type | Meaning |
|---|---|---|
| `concentration` | `Series` `[..., S, R]` | Unscaled concentration control coefficients: the change of each steady-state concentration per unit change in the rate of each reaction. |
| `flux` | `Series` `[..., R, R]` | Unscaled flux control coefficients: the change of each steady-state flux per unit change in the rate of each reaction. |

## Parameters

`stoichiometry`
: The matrix `N` `[S, R]`.

`elasticity`
: The elasticities `[..., R, S]`, from [`ctl::elasticities`](elasticities.md) or in closed form; lanes in the leading axes.

`conservation`
: The matrix `Gamma` `[C, S]` from [`ctl::conservation_laws`](conservation_laws.md), or an undefined `Series` when the network has no conservation.

## Returns

`ctl::Coefficients` with fields:

| Field | Type | Meaning |
|---|---|---|
| `concentration` | `Series` `[..., S, R]` | Unscaled concentration control coefficients: the change of each steady-state concentration per unit change in the rate of each reaction. |
| `flux` | `Series` `[..., R, R]` | Unscaled flux control coefficients: the change of each steady-state flux per unit change in the rate of each reaction. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the shapes do not match, or when the network has conservation laws that were not passed, because `N E` is then singular.

## Practical Examples

### Example 1

The open pathway. In a linear chain every flux responds the same way to a change of one enzyme, so the three rows of the flux coefficients are equal. The scaled flux coefficients, `C_ij v_j / v_i`, are positive and sum to 1.

<!-- example: natsci/reference/control/coefficients_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto c = ctl::coefficients(stoich, elasticity);
  out.writeln("flux coefficients, row 1 =", c.flux.select(0, 0).items<double>());
  out.writeln("flux coefficients, row 3 =", c.flux.select(0, 2).items<double>());
  const double j = 24.0 / 17.0;
  const auto v = pluss::make_series({j, j, j});
  const auto scaled = c.flux.mul(v.unsqueeze(0)).div(v.unsqueeze(-1));
  out.writeln("scaled, row 1 =", scaled.select(0, 0).items<double>(), " sum =", scaled.select(0, 0).sum().item<double>());
}
```

Output

```text
flux coefficients, row 1 = [0.70588, 0.17647, 0.11765]
flux coefficients, row 3 = [0.70588, 0.17647, 0.11765]
scaled, row 1 = [0.70588, 0.17647, 0.11765]  sum = 1.00000
```
<!-- /example -->

### Example 2

Concentration coefficients: raising the rate of the supply reaction R1 raises both metabolites, raising R2 lowers S1 and raises S2, and raising R3 lowers both. The scaled coefficients of each metabolite sum to 0, at the steady state `S1 = 1.17647`, `S2 = 0.94118`, `J = 1.41176`.

<!-- example: natsci/reference/control/coefficients_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto c = ctl::coefficients(stoich, elasticity);
  const double j = 24.0 / 17.0;
  const auto v = pluss::make_series({j, j, j}), x = pluss::make_series({1.1764705882352942, 0.9411764705882353});
  const auto scaled = c.concentration.mul(v.unsqueeze(0)).div(x.unsqueeze(-1));
  out.writeln("scaled S1 =", scaled.select(0, 0).items<double>(), " sum =", scaled.select(0, 0).sum().item<double>());
  out.writeln("scaled S2 =", scaled.select(0, 1).items<double>(), " sum =", scaled.select(0, 1).sum().item<double>());
}
```

Output

```text
scaled S1 = [0.70588, -0.42353, -0.28235]  sum = -0.00000
scaled S2 = [0.70588, 0.17647, -0.88235]  sum = -0.00000
```
<!-- /example -->

### Example 3

Checked against a perturbation: scaling the rate of R3 up by 1% changes the steady-state flux by `0.01` times its scaled coefficient, found by solving the new steady state.

<!-- example: natsci/reference/control/coefficients_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto c = ctl::coefficients(stoich, elasticity);
  const double j = 24.0 / 17.0;
  const auto v = pluss::make_series({j, j, j});
  const double predicted = c.flux.select(0, 2).select(0, 2).item<double>();
  const double delta = 1e-4;
  const auto perturbed = [&](const pluss::Series &x) { return rates(x).mul(pluss::make_series({1.0, 1.0, 1.0 + delta})); };
  const auto s = ctl::steady_state(perturbed, stoich, pluss::make_series({1.0, 1.0}), none, none);
  const double flux = 1.5 * (1.0 + delta) * s.state.items<double>()[1];
  out.writeln("coefficient of R3 over J =", predicted, " from the perturbation =", (flux / j - 1.0) / delta);
}
```

Output

```text
coefficient of R3 over J = 0.11765  from the perturbation = 0.11764
```
<!-- /example -->

### Example 4

A network with conservation: `A <-> B <-> C` needs the conservation matrix, and without it the call says so. With it, the concentration coefficients satisfy `Gamma C^S = 0`.

<!-- example: natsci/reference/control/coefficients_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(1));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const auto elasticity = pluss::make_series({1.0, -0.5, 0.0,   0.0, 2.0, -1.0}).reshape({2, 3});
  const auto gamma = ctl::conservation_laws(stoich);
  const auto c = ctl::coefficients(stoich, elasticity, gamma);
  out.writeln("Gamma C^S =", gamma.matmul(c.concentration).abs().amax().item<double>());
  try {
    ctl::coefficients(stoich, elasticity);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
Gamma C^S = 1.7e-16
natsci: control::coefficients: the network has moiety conservation laws that were not passed (use control::conservation_laws(N)), so N E is singular
```
<!-- /example -->

## See Also

- [`ctl::elasticities`](elasticities.md) gives the elasticities.
- [`ctl::response`](response.md) turns the coefficients into responses to parameters.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="conservation_laws.html">
    <span class="label">Previous</span>
    <span class="title">conservation_laws</span>
  </a>
  <a class="next-link" href="steady_state.html">
    <span class="label">Next</span>
    <span class="title">steady_state</span>
  </a>
</div>
<!-- apiref:nav:end -->
