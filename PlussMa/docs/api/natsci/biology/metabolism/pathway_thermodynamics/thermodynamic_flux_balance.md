# `pth::thermodynamic_flux_balance`

[Back to Pathway thermodynamics](../pathway_thermodynamics.md)

Flux balance with the second law enforced on every reaction.

## Signature

```cpp
pth::TfaResult pth::thermodynamic_flux_balance(
    const pth::TfaNetwork& net,
    const pluss::subsp::math::lp::MipOptions& opt = {});
```

## What It Does

Ordinary flux balance lets a reaction run in either direction wherever its bounds allow. Thermodynamics-based flux balance couples the fluxes to the concentrations: a reaction may carry forward flux only if its Gibbs energy `dG = dG0 + RT sum S ln c` is negative for some allowed concentrations, and reverse flux only if it is positive. Each constrained reaction gets a binary variable `z` that picks its direction, and the problem is solved as a mixed-integer programme that maximises the objective over fluxes, log concentrations and directions. Exchange and biomass reactions are marked as not constrained.

`pth::TfaNetwork` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `stoichiometry` | `Series` `[C, R]` | none | Compounds by reactions. |
| `dg0` | `Series` `[R]` | none | Standard reaction energies in kJ/mol; ignored for reactions that are not constrained. |
| `lower`, `upper` | `std::vector<double>` | none | Net flux bounds; a negative lower bound allows reverse flux. |
| `constrained` | `std::vector<char>` | none | 1 for a reaction that obeys the second law, 0 for exchanges and biomass. |
| `c_min`, `c_max` | `std::vector<double>` | none | Concentration bounds of each compound, in M. |
| `objective` | `std::vector<double>` | none | The coefficients of the flux combination to maximise. |
| `temperature` | `double` | 298.15 | Temperature in K. |
| `epsilon` | `double` | 1e-6 | The margin by which `dG` must be strictly negative or positive, in kJ/mol. |
| `big_m_flux` | `double` | 1000 | An upper limit on any flux used to link the direction variables; it must exceed every flux bound. |

`pth::TfaResult` with fields:

| Field | Type | Meaning |
|---|---|---|
| `status` | status of the programme | `Optimal` when a solution was found, `Infeasible` when the bounds and the second law cannot be met together. |
| `objective` | `double` | The maximised objective. |
| `flux` | `std::vector<double>` | The net flux of each reaction. |
| `ln_concentration` | `std::vector<double>` | The logarithm of the concentration of each compound. |
| `delta_g` | `std::vector<double>` | The Gibbs energy of each reaction at those concentrations, kJ/mol. |
| `forward` | `std::vector<char>` | 1 when the reaction is allowed forward flux, 0 when reverse. |

`pluss::subsp::math::lp::MipOptions` sets the limits of the integer search; its useful fields are `time_limit_seconds`, `node_limit` and the gaps `rel_gap` and `abs_gap`.

## Parameters

`net`
: The network, with the fields above.

`opt`
: Limits of the branch-and-bound search.

## Returns

`pth::TfaResult`, see the fields above.

## Errors

No exception is raised for an infeasible problem: `status` reports it and the other fields are empty.

## Practical Examples

### Example 1

A downhill step, `dG0 = -5` kJ/mol, between an uptake and an export. The second law allows the forward flux: the export reaches 10, the step runs forward, and its Gibbs energy is negative.

<!-- example: natsci/reference/pathway_thermodynamics/thermodynamic_flux_balance_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // R1: -> A (uptake, 0..10), R2: A <-> B (net flux -10..10, obeys the second law), R3: B -> (export, 0..10); maximise the export
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::TfaNetwork net{.stoichiometry = stoich, .dg0 = pluss::make_series({0.0, -5.0, 0.0}), .lower = {0.0, -10.0, 0.0}, .upper = {10.0, 10.0, 10.0}, .constrained = {0, 1, 0},
                      .c_min = {1e-6, 1e-6}, .c_max = {1e-2, 1e-2}, .objective = {0.0, 0.0, 1.0}};
  const auto r = pth::thermodynamic_flux_balance(net);
  out.writeln("status =", static_cast<int>(r.status), " objective =", r.objective);
  out.writeln("flux =", pluss::make_series(r.flux).items<double>(), " forward =", static_cast<int>(r.forward[1]));
  out.writeln("dG of R2 =", r.delta_g[1], " (kJ/mol)");
}
```

Output

```text
status = 0  objective = 10.0000
flux = [10.0000, 10.0000, 10.0000]  forward = 1
dG of R2 = -5.0000  (kJ/mol)
```
<!-- /example -->

### Example 2

An uphill step, `dG0 = +40` kJ/mol: even at the most favourable concentrations `dG = 40 - RT ln 10^4 = 17.2` kJ/mol stays positive, so the step cannot carry forward flux and the export is 0. Without the second law (the step not constrained) the export would be 10.

<!-- example: natsci/reference/pathway_thermodynamics/thermodynamic_flux_balance_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // R1: -> A (uptake, 0..10), R2: A <-> B (net flux -10..10, obeys the second law), R3: B -> (export, 0..10); maximise the export
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::TfaNetwork net{.stoichiometry = stoich, .dg0 = pluss::make_series({0.0, -5.0, 0.0}), .lower = {0.0, -10.0, 0.0}, .upper = {10.0, 10.0, 10.0}, .constrained = {0, 1, 0},
                      .c_min = {1e-6, 1e-6}, .c_max = {1e-2, 1e-2}, .objective = {0.0, 0.0, 1.0}};
  net.dg0 = pluss::make_series({0.0, 40.0, 0.0});
  const auto blocked = pth::thermodynamic_flux_balance(net);
  net.constrained = {0, 0, 0};
  const auto free_flux = pth::thermodynamic_flux_balance(net);
  out.writeln("with the second law =", blocked.objective, " without =", free_flux.objective);
  out.writeln("most favourable dG =", 40.0 - rt * std::log(1e4));
}
```

Output

```text
with the second law = 0.0000  without = 10.0000
most favourable dG = 17.1680
```
<!-- /example -->

### Example 3

The concentration range decides feasibility: a step of `dG0 = +15` kJ/mol is feasible when the concentrations may span `10^4` (`15 - 22.8 < 0`) and infeasible when they span only `10^2` (`15 - 11.4 > 0`).

<!-- example: natsci/reference/pathway_thermodynamics/thermodynamic_flux_balance_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // R1: -> A (uptake, 0..10), R2: A <-> B (net flux -10..10, obeys the second law), R3: B -> (export, 0..10); maximise the export
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::TfaNetwork net{.stoichiometry = stoich, .dg0 = pluss::make_series({0.0, -5.0, 0.0}), .lower = {0.0, -10.0, 0.0}, .upper = {10.0, 10.0, 10.0}, .constrained = {0, 1, 0},
                      .c_min = {1e-6, 1e-6}, .c_max = {1e-2, 1e-2}, .objective = {0.0, 0.0, 1.0}};
  net.dg0 = pluss::make_series({0.0, 15.0, 0.0});
  out.writeln("range 1e-6 to 1e-2: export =", pth::thermodynamic_flux_balance(net).objective);
  net.c_min = {1e-4, 1e-4};
  out.writeln("range 1e-4 to 1e-2: export =", pth::thermodynamic_flux_balance(net).objective);
  out.writeln("RT ln(10^4) =", rt * std::log(1e4), " RT ln(10^2) =", rt * std::log(1e2));
}
```

Output

```text
range 1e-6 to 1e-2: export = 10.0000
range 1e-4 to 1e-2: export = 0.0000
RT ln(10^4) = 22.8320  RT ln(10^2) = 11.4160
```
<!-- /example -->

### Example 4

Search limits and an infeasible problem: with a forced export of at least 5 through the uphill step the problem has no solution, and the status says so. A limit on the search nodes is passed as `opt`.

<!-- example: natsci/reference/pathway_thermodynamics/thermodynamic_flux_balance_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // R1: -> A (uptake, 0..10), R2: A <-> B (net flux -10..10, obeys the second law), R3: B -> (export, 0..10); maximise the export
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::TfaNetwork net{.stoichiometry = stoich, .dg0 = pluss::make_series({0.0, -5.0, 0.0}), .lower = {0.0, -10.0, 0.0}, .upper = {10.0, 10.0, 10.0}, .constrained = {0, 1, 0},
                      .c_min = {1e-6, 1e-6}, .c_max = {1e-2, 1e-2}, .objective = {0.0, 0.0, 1.0}};
  net.dg0 = pluss::make_series({0.0, 40.0, 0.0});
  net.lower = {0.0, -10.0, 5.0};
  pluss::subsp::math::lp::MipOptions options;
  options.node_limit = 1000;
  const auto r = pth::thermodynamic_flux_balance(net, options);
  out.writeln("status =", static_cast<int>(r.status), " (1 means infeasible)");
}
```

Output

```text
status = 1  (1 means infeasible)
```
<!-- /example -->

## See Also

- [`pth::max_min_driving_force`](max_min_driving_force.md) tests one pathway for thermodynamic feasibility.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="max_min_driving_force.html">
    <span class="label">Previous</span>
    <span class="title">max_min_driving_force</span>
  </a>
</div>
<!-- apiref:nav:end -->
