# `pth::max_min_driving_force`

[Back to Pathway thermodynamics](../pathway_thermodynamics.md)

The largest smallest driving force a pathway can have within concentration bounds.

## Signature

```cpp
pth::MdfResult pth::max_min_driving_force(
    const pth::Pathway& p);
```

## What It Does

A pathway can carry flux only if every reaction has a negative Gibbs energy of reaction, `dG = dG0 + RT sum_i S_ij ln c_i`. With the concentrations free between bounds, the question is how much margin the worst reaction has. The max-min driving force (MDF) is that margin, found by one linear programme in the log concentrations `x` and the margin `B`:

```{math}
\max B \quad \text{subject to} \quad -(\Delta G^0_j + RT\,(S^{T} x)_j) \ge B, \qquad \ln c_{\min} \le x \le \ln c_{\max}.
```

It is positive exactly when the pathway is thermodynamically feasible. A small MDF means a thermodynamic bottleneck; the shadow prices say which reactions limit it. Energies are in kJ/mol and concentrations in M, with 1 M the standard state.

`pth::Pathway` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `stoichiometry` | `Series` `[C, R]` | none | Compounds by reactions, with the reactions oriented along the net flux of the pathway. |
| `dg0` | `Series` `[R]` | none | Transformed standard reaction energy in kJ/mol; positive is uphill. |
| `c_min`, `c_max` | `std::vector<double>` | none | Smallest and largest allowed concentration of each compound, in M. |
| `ratios` | `std::vector<pth::Ratio>` | empty | Fixed concentration ratios, such as ATP/ADP. |
| `temperature` | `double` | 298.15 | Temperature in K; the thermal energy is `RT`. |

`pth::Ratio` with fields `numerator` and `denominator` (compound indices) and `ratio` (the fixed value of `[numerator] / [denominator]`).

`pth::MdfResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `status` | status of the linear programme | `Optimal` when a solution was found. |
| `mdf` | `double` | The maximum, over the allowed concentrations, of the smallest driving force along the pathway, in kJ/mol. Positive means the pathway can run forward. |
| `ln_concentration` | `std::vector<double>` | The logarithm of the concentration of each compound at the optimum. |
| `driving_force` | `std::vector<double>` | The driving force of each reaction at that optimum, `-dG`, in kJ/mol. |
| `shadow_price` | `std::vector<double>` | For each reaction, how much the MDF would improve per kJ/mol of added driving force: positive for the bottleneck reactions, which sit exactly at the MDF, and 0 for the others. |

## Parameters

`p`
: The pathway, with the fields above.

## Returns

`pth::MdfResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `status` | status of the linear programme | `Optimal` when a solution was found. |
| `mdf` | `double` | The maximum, over the allowed concentrations, of the smallest driving force along the pathway, in kJ/mol. Positive means the pathway can run forward. |
| `ln_concentration` | `std::vector<double>` | The logarithm of the concentration of each compound at the optimum. |
| `driving_force` | `std::vector<double>` | The driving force of each reaction at that optimum, `-dG`, in kJ/mol. |
| `shadow_price` | `std::vector<double>` | For each reaction, how much the MDF would improve per kJ/mol of added driving force: positive for the bottleneck reactions, which sit exactly at the MDF, and 0 for the others. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the number of concentration bounds is not the number of compounds. If the programme cannot be solved, `status` is not `Optimal` and the other fields are empty.

## Practical Examples

### Example 1

Two steps with total standard energy +5 - 10 = -5 kJ/mol and concentrations spanning four orders of magnitude. The best split gives both reactions the same driving force, `(5 + RT ln 10^4) / 2`, and both are bottlenecks with shadow price 1/2.

<!-- example: natsci/reference/pathway_thermodynamics/max_min_driving_force_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // A -> B -> C: R1 is uphill alone (+5 kJ/mol), R2 is strongly downhill (-10 kJ/mol); every concentration between 1 uM and 10 mM
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::Pathway path{.stoichiometry = stoich, .dg0 = pluss::make_series({5.0, -10.0}), .c_min = {1e-6, 1e-6, 1e-6}, .c_max = {1e-2, 1e-2, 1e-2}};
  const auto r = pth::max_min_driving_force(path);
  out.writeln("MDF =", r.mdf, " closed =", (5.0 + rt * std::log(1e4)) / 2.0);
  out.writeln("driving forces =", pluss::make_series(r.driving_force).items<double>());
  out.writeln("shadow prices  =", pluss::make_series(r.shadow_price).items<double>());
  out.print_defaults(PrintOptions{}.sci(3));
  out.writeln("concentrations A, B, C (M) =", pluss::make_series(r.ln_concentration).exp().items<double>());
}
```

Output

```text
MDF = 13.9160  closed = 13.9160
driving forces = [13.9160, 13.9160]
shadow prices  = [0.5000, 0.5000]
concentrations A, B, C (M) = [1.000e-02, 4.854e-06, 1.000e-06]
```
<!-- /example -->

### Example 2

An infeasible pathway: both steps uphill, +30 and +10 kJ/mol. The margin is negative, `(-40 + RT ln 10^4) / 2`, so no concentrations within the bounds allow the pathway to run forward.

<!-- example: natsci/reference/pathway_thermodynamics/max_min_driving_force_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // A -> B -> C: R1 is uphill alone (+5 kJ/mol), R2 is strongly downhill (-10 kJ/mol); every concentration between 1 uM and 10 mM
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::Pathway path{.stoichiometry = stoich, .dg0 = pluss::make_series({5.0, -10.0}), .c_min = {1e-6, 1e-6, 1e-6}, .c_max = {1e-2, 1e-2, 1e-2}};
  path.dg0 = pluss::make_series({30.0, 10.0});
  const auto r = pth::max_min_driving_force(path);
  out.writeln("MDF =", r.mdf, " closed =", (-40.0 + rt * std::log(1e4)) / 2.0, " feasible =", r.mdf > 0.0);
}
```

Output

```text
MDF = -8.5840  closed = -8.5840  feasible = false
```
<!-- /example -->

### Example 3

A fixed ratio: `A + ATP -> B + ADP` with ATP/ADP held at 10. The ratio adds `RT ln 10` of driving force to the reaction, on top of the concentration range of A and B: `MDF = -dG0 + RT ln 10 + RT ln 10^4` for `dG0 = +20`.

<!-- example: natsci/reference/pathway_thermodynamics/max_min_driving_force_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto stoich = pluss::make_series({-1.0, 1.0, -1.0, 1.0}).reshape({4, 1});
  const double rt = pth::gas_constant_kj() * 298.15;
  const pth::Pathway path{.stoichiometry = stoich, .dg0 = pluss::make_series({20.0}), .c_min = {1e-6, 1e-6, 1e-3, 1e-3}, .c_max = {1e-2, 1e-2, 1e-2, 1e-2},
                          .ratios = {{.numerator = 2, .denominator = 3, .ratio = 10.0}}};
  const auto r = pth::max_min_driving_force(path);
  const auto c = pluss::make_series(r.ln_concentration).exp();
  out.writeln("MDF =", r.mdf, " closed =", -20.0 + rt * std::log(10.0) + rt * std::log(1e4));
  out.writeln("ATP / ADP =", c.items<double>()[2] / c.items<double>()[3]);
}
```

Output

```text
MDF = 8.5400  closed = 8.5400
ATP / ADP = 10.0000
```
<!-- /example -->

### Example 4

Temperature: the same pathway at 280 K, 298.15 K and 320 K. Only the thermal energy `RT` changes, and the margin grows with it.

<!-- example: natsci/reference/pathway_thermodynamics/max_min_driving_force_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // A -> B -> C: R1 is uphill alone (+5 kJ/mol), R2 is strongly downhill (-10 kJ/mol); every concentration between 1 uM and 10 mM
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::Pathway path{.stoichiometry = stoich, .dg0 = pluss::make_series({5.0, -10.0}), .c_min = {1e-6, 1e-6, 1e-6}, .c_max = {1e-2, 1e-2, 1e-2}};
  for (double t : {280.0, 298.15, 320.0}) {
    path.temperature = t;
    out.writeln("T =", t, " MDF =", pth::max_min_driving_force(path).mdf, " closed =", (5.0 + pth::gas_constant_kj() * t * std::log(1e4)) / 2.0);
  }
}
```

Output

```text
T = 280.0000  MDF = 13.2211  closed = 13.2211
T = 298.1500  MDF = 13.9160  closed = 13.9160
T = 320.0000  MDF = 14.7526  closed = 14.7526
```
<!-- /example -->

### Example 5

Bounds that do not match the compounds are rejected.

<!-- example: natsci/reference/pathway_thermodynamics/max_min_driving_force_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A -> B -> C: R1 is uphill alone (+5 kJ/mol), R2 is strongly downhill (-10 kJ/mol); every concentration between 1 uM and 10 mM
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::Pathway path{.stoichiometry = stoich, .dg0 = pluss::make_series({5.0, -10.0}), .c_min = {1e-6, 1e-6, 1e-6}, .c_max = {1e-2, 1e-2, 1e-2}};
  path.c_min = {1e-6, 1e-6};
  try {
    pth::max_min_driving_force(path);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: mdf: one concentration bound per compound
```
<!-- /example -->

## See Also

- [`pth::thermodynamic_flux_balance`](thermodynamic_flux_balance.md) adds fluxes and decides each reaction's direction.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="thermodynamic_flux_balance.html">
    <span class="label">Next</span>
    <span class="title">thermodynamic_flux_balance</span>
  </a>
</div>
<!-- apiref:nav:end -->
