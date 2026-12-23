# `reacting::react`

[Back to Compressible reacting flow](../gasreacting.md)

The chemistry of one time step, at constant density and energy.

## Signature

```cpp
gas::reacting::ReactionResult gas::reacting::react(
    const gas::reacting::State& state,
    const spatial::PeriodicGrid& grid,
    common::ScalarQuantity<common::Time> width,
    const gas::reacting::Model& model,
    const common::stiff::Options& options = {});
```

## What It Does

Integrates the reactions in every cell for the time `width` with a stiff implicit solver, holding the density, the momentum density and the energy density fixed: the partial densities change, and the temperature follows from the energy. The cells are independent, so every cell is advanced by its own chemistry. Use it as the reaction half of a split step, after or before the transport of the flow. The solver controls its own step, so the width may be many times the time scale of the fastest reaction.

## Parameters

`state`
: The `gas::reacting::State`: the density, momentum density, total energy density and the partial density of every species.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`width`
: The time to integrate, in seconds; positive and finite.

`model`
: The `gas::reacting::Model` of the mixture: the reaction mechanism with the species' thermodynamic data, the ideal-gas relations built from it, and the floors `density_floor` and `pressure_floor`, both 1e-12 by default. It is built from a `chemistry::kinetics::Mechanism`; the reactions must conserve mass with the molar masses of the species.

`options`
: `common::stiff::Options` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `rtol` | `double` | `1e-6` | The relative tolerance of the solver; lower it for a more accurate composition. |
| `atol` | `double` | `1e-10` | The absolute tolerance, in mol/m³. |
| `max_steps` | `std::int64_t` | `200000` | The most steps the solver takes; a run that needs more is an error. |
| `h_initial` | `double` | `0` | The first step; 0 chooses it automatically. |
| `h_max` | `double` | infinity | The largest step the solver may take. |
| `fd_relative_step` | `double` | `1.5e-8` | The relative step of the finite-difference Jacobian. |

## Returns

A `gas::reacting::ReactionResult` with `state`, the new state, `steps` and `rejected`, the steps the solver accepted and rejected, `rhs_evaluations` and `jacobian_evaluations`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::reacting`) when the width is not positive and finite, the state is not valid for the model, the integration does not converge within `max_steps`, or the chemistry produces no positive mixture mass.

## Practical Examples

### Example 1

The fuel and the oxidizer are at the same molar concentration {math}`c_0` = 17.5 mol/m³, so the reaction {math}`c' = -kc^2` has the solution {math}`c(t) = c_0/(1 + kc_0t)` with {math}`kc_0 = 350` s⁻¹; the fuel fraction after 1, 3 and 10 ms is compared with it.

<!-- example: natsci/reference/gasreacting/react_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace reacting = pluss::subsp::natsci::physics::fluids::gas::reacting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace reacting = gas::reacting;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const double ru = 8.314462618;  // J/(mol K)
  // a species with a constant heat capacity of 3.5 R, and the heat of formation a6 R (a6 in kelvin)
  const auto species_data = [](const char *name, double mass, double a6, const char *element) {
    chemistry::thermo::SpeciesData value;
    value.name = name;
    value.composition = {{element, 1.0}};
    value.molar_mass = mass;
    value.t_min = 200.0;
    value.t_mid = 1000.0;
    value.t_max = 5000.0;
    value.low = {3.5, 0.0, 0.0, 0.0, 0.0, a6, 0.0};
    value.high = value.low;
    return value;
  };
  // fuel F (2 g/mol) + oxidizer O (32 g/mol) -> product P (34 g/mol), irreversible, with the rate constant k = 20 m^3/(mol s), released heat 3000 R per mole
  const auto make_model = [&](double k = 20.0) {
    std::vector<chemistry::thermo::SpeciesData> data{species_data("F", 0.002, 0.0, "F"), species_data("O", 0.032, 0.0, "O"), species_data("P", 0.034, -3000.0, "P")};
    chemistry::kinetics::ReactionSpec reaction;
    reaction.reactants = {{"F", 1.0}, {"O", 1.0}};
    reaction.products = {{"P", 1.0}};
    reaction.a = k;
    reaction.reversible = false;
    return reacting::Model(chemistry::kinetics::Mechanism(data, {reaction}, pluss::series::make({300.0}).to(f64)));
  };
  const std::int64_t cells = 6;
  const auto grid = spatial::make_periodic_grid({cells}, {ScalarQuantity<common::Length>::from_si(1.0 / 6.0)});
  const std::vector<double> molar = {0.002, 0.032, 0.034};
  // the mass fractions F 0.05, O 0.80, P 0.15 in every cell
  const auto fractions = [&](double f = 0.05, double o = 0.80, double p = 0.15) {
    return pluss::series::make({f, o, p}, {3, 1}).to(f64).mul(pluss::series::ones({1, cells}, f64));
  };
  // the state of density 0.7 kg/m^3 moving at 12 m/s at the temperature t, with the given fractions
  const auto start = [&](const reacting::Model &model, const pluss::Series &t, const pluss::Series &y) {
    return reacting::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({cells}, 0.7, f64)),
                               SeriesQuantity<common::Speed>::from_si(pluss::series::full({1, cells}, 12.0, f64)),
                               SeriesQuantity<common::Temperature>::from_si(t), y, grid, model);
  };
  const auto uniform = [&](double t) { return pluss::series::full({cells}, t, f64); };
  // the mixture gas constant R_u sum(Y_k / M_k) of the fractions y (species along the first axis)
  const auto mixture_r = [&](const pluss::Series &y) {
    const auto inv = pluss::series::make({1.0 / 0.002, 1.0 / 0.032, 1.0 / 0.034}).to(f64).reshape({3, 1});
    return y.mul(inv).sum(0, false).mul(ru);
  };
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto model = make_model();
  const auto s = start(model, uniform(1200.0), fractions());
  for (const double t : {0.001, 0.003, 0.01}) {
    const auto r = reacting::react(s, grid, seconds(t), model);
    const double c = flat(r.state.partial_density().si_value().select(1, 0).select(0, 0))[0] / 0.002;
    out.writeln("t =", t, " fuel concentration =", c, " exact =", 17.5 / (1.0 + 350.0 * t), " steps =", r.steps);
  }
}
```

Output

```text
t = 0.00100  fuel concentration = 12.96292  exact = 12.96296  steps = 25
t = 0.00300  fuel concentration = 8.53649  exact = 8.53659  steps = 49
t = 0.01000  fuel concentration = 3.88881  exact = 3.88889  steps = 92
```
<!-- /example -->

### Example 2

The chemistry changes only the composition: the density, the momentum density and the energy density are the same after the step, and the heat released shows as a rise in temperature and pressure.

<!-- example: natsci/reference/gasreacting/react_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace reacting = pluss::subsp::natsci::physics::fluids::gas::reacting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace reacting = gas::reacting;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const double ru = 8.314462618;  // J/(mol K)
  // a species with a constant heat capacity of 3.5 R, and the heat of formation a6 R (a6 in kelvin)
  const auto species_data = [](const char *name, double mass, double a6, const char *element) {
    chemistry::thermo::SpeciesData value;
    value.name = name;
    value.composition = {{element, 1.0}};
    value.molar_mass = mass;
    value.t_min = 200.0;
    value.t_mid = 1000.0;
    value.t_max = 5000.0;
    value.low = {3.5, 0.0, 0.0, 0.0, 0.0, a6, 0.0};
    value.high = value.low;
    return value;
  };
  // fuel F (2 g/mol) + oxidizer O (32 g/mol) -> product P (34 g/mol), irreversible, with the rate constant k = 20 m^3/(mol s), released heat 3000 R per mole
  const auto make_model = [&](double k = 20.0) {
    std::vector<chemistry::thermo::SpeciesData> data{species_data("F", 0.002, 0.0, "F"), species_data("O", 0.032, 0.0, "O"), species_data("P", 0.034, -3000.0, "P")};
    chemistry::kinetics::ReactionSpec reaction;
    reaction.reactants = {{"F", 1.0}, {"O", 1.0}};
    reaction.products = {{"P", 1.0}};
    reaction.a = k;
    reaction.reversible = false;
    return reacting::Model(chemistry::kinetics::Mechanism(data, {reaction}, pluss::series::make({300.0}).to(f64)));
  };
  const std::int64_t cells = 6;
  const auto grid = spatial::make_periodic_grid({cells}, {ScalarQuantity<common::Length>::from_si(1.0 / 6.0)});
  const std::vector<double> molar = {0.002, 0.032, 0.034};
  // the mass fractions F 0.05, O 0.80, P 0.15 in every cell
  const auto fractions = [&](double f = 0.05, double o = 0.80, double p = 0.15) {
    return pluss::series::make({f, o, p}, {3, 1}).to(f64).mul(pluss::series::ones({1, cells}, f64));
  };
  // the state of density 0.7 kg/m^3 moving at 12 m/s at the temperature t, with the given fractions
  const auto start = [&](const reacting::Model &model, const pluss::Series &t, const pluss::Series &y) {
    return reacting::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({cells}, 0.7, f64)),
                               SeriesQuantity<common::Speed>::from_si(pluss::series::full({1, cells}, 12.0, f64)),
                               SeriesQuantity<common::Temperature>::from_si(t), y, grid, model);
  };
  const auto uniform = [&](double t) { return pluss::series::full({cells}, t, f64); };
  // the mixture gas constant R_u sum(Y_k / M_k) of the fractions y (species along the first axis)
  const auto mixture_r = [&](const pluss::Series &y) {
    const auto inv = pluss::series::make({1.0 / 0.002, 1.0 / 0.032, 1.0 / 0.034}).to(f64).reshape({3, 1});
    return y.mul(inv).sum(0, false).mul(ru);
  };
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto model = make_model();
  const auto s = start(model, uniform(1200.0), fractions());
  const auto r = reacting::react(s, grid, seconds(0.01), model);
  out.writeln("largest change: density =", flat(r.state.density().si_value().sub(s.density().si_value()).abs().amax())[0], " momentum =", flat(r.state.momentum().si_value().sub(s.momentum().si_value()).abs().amax())[0], " energy =", flat(r.state.energy().si_value().sub(s.energy().si_value()).abs().amax())[0]);
  out.writeln("temperature =", flat(reacting::temperature(s, grid, model).si_value().select(0, 0))[0], "->", flat(reacting::temperature(r.state, grid, model).si_value().select(0, 0))[0], " pressure =", flat(reacting::pressure(s, grid, model).si_value().select(0, 0))[0], "->", flat(reacting::pressure(r.state, grid, model).si_value().select(0, 0))[0]);
}
```

Output

```text
largest change: density = 0.000  momentum = 0.000  energy = 0.000
temperature = 1200.000 -> 2534.591  pressure = 380019.850 -> 515823.509
```
<!-- /example -->

### Example 3

Every cell burns by its own chemistry: cells with different oxidizer fractions end with different compositions, and a cell without oxidizer does not change.

<!-- example: natsci/reference/gasreacting/react_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace reacting = pluss::subsp::natsci::physics::fluids::gas::reacting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace reacting = gas::reacting;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const double ru = 8.314462618;  // J/(mol K)
  // a species with a constant heat capacity of 3.5 R, and the heat of formation a6 R (a6 in kelvin)
  const auto species_data = [](const char *name, double mass, double a6, const char *element) {
    chemistry::thermo::SpeciesData value;
    value.name = name;
    value.composition = {{element, 1.0}};
    value.molar_mass = mass;
    value.t_min = 200.0;
    value.t_mid = 1000.0;
    value.t_max = 5000.0;
    value.low = {3.5, 0.0, 0.0, 0.0, 0.0, a6, 0.0};
    value.high = value.low;
    return value;
  };
  // fuel F (2 g/mol) + oxidizer O (32 g/mol) -> product P (34 g/mol), irreversible, with the rate constant k = 20 m^3/(mol s), released heat 3000 R per mole
  const auto make_model = [&](double k = 20.0) {
    std::vector<chemistry::thermo::SpeciesData> data{species_data("F", 0.002, 0.0, "F"), species_data("O", 0.032, 0.0, "O"), species_data("P", 0.034, -3000.0, "P")};
    chemistry::kinetics::ReactionSpec reaction;
    reaction.reactants = {{"F", 1.0}, {"O", 1.0}};
    reaction.products = {{"P", 1.0}};
    reaction.a = k;
    reaction.reversible = false;
    return reacting::Model(chemistry::kinetics::Mechanism(data, {reaction}, pluss::series::make({300.0}).to(f64)));
  };
  const std::int64_t cells = 6;
  const auto grid = spatial::make_periodic_grid({cells}, {ScalarQuantity<common::Length>::from_si(1.0 / 6.0)});
  const std::vector<double> molar = {0.002, 0.032, 0.034};
  // the mass fractions F 0.05, O 0.80, P 0.15 in every cell
  const auto fractions = [&](double f = 0.05, double o = 0.80, double p = 0.15) {
    return pluss::series::make({f, o, p}, {3, 1}).to(f64).mul(pluss::series::ones({1, cells}, f64));
  };
  // the state of density 0.7 kg/m^3 moving at 12 m/s at the temperature t, with the given fractions
  const auto start = [&](const reacting::Model &model, const pluss::Series &t, const pluss::Series &y) {
    return reacting::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({cells}, 0.7, f64)),
                               SeriesQuantity<common::Speed>::from_si(pluss::series::full({1, cells}, 12.0, f64)),
                               SeriesQuantity<common::Temperature>::from_si(t), y, grid, model);
  };
  const auto uniform = [&](double t) { return pluss::series::full({cells}, t, f64); };
  // the mixture gas constant R_u sum(Y_k / M_k) of the fractions y (species along the first axis)
  const auto mixture_r = [&](const pluss::Series &y) {
    const auto inv = pluss::series::make({1.0 / 0.002, 1.0 / 0.032, 1.0 / 0.034}).to(f64).reshape({3, 1});
    return y.mul(inv).sum(0, false).mul(ru);
  };
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto model = make_model();
  const auto y = pluss::series::make({{0.05, 0.05, 0.05, 0.05, 0.05, 0.05}, {0.95, 0.80, 0.50, 0.20, 0.05, 0.0}, {0.0, 0.15, 0.45, 0.75, 0.90, 0.95}}).to(f64);
  const auto s = start(model, uniform(1200.0), y);
  const auto r = reacting::react(s, grid, seconds(0.005), model);
  out.writeln("fuel before =", flat(reacting::mass_fractions(s, grid).select(0, 0)));
  out.writeln("fuel after =", flat(reacting::mass_fractions(r.state, grid).select(0, 0)));
}
```

Output

```text
fuel before = [0.0500, 0.0500, 0.0500, 0.0500, 0.0500, 0.0500]
fuel after = [0.0145, 0.0182, 0.0277, 0.0402, 0.0474, 0.0500]
```
<!-- /example -->

### Example 4

A tighter tolerance costs more work: the number of steps and of right-hand-side evaluations of the solver at the default tolerance and at 1e-10.

<!-- example: natsci/reference/gasreacting/react_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace reacting = pluss::subsp::natsci::physics::fluids::gas::reacting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace reacting = gas::reacting;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const double ru = 8.314462618;  // J/(mol K)
  // a species with a constant heat capacity of 3.5 R, and the heat of formation a6 R (a6 in kelvin)
  const auto species_data = [](const char *name, double mass, double a6, const char *element) {
    chemistry::thermo::SpeciesData value;
    value.name = name;
    value.composition = {{element, 1.0}};
    value.molar_mass = mass;
    value.t_min = 200.0;
    value.t_mid = 1000.0;
    value.t_max = 5000.0;
    value.low = {3.5, 0.0, 0.0, 0.0, 0.0, a6, 0.0};
    value.high = value.low;
    return value;
  };
  // fuel F (2 g/mol) + oxidizer O (32 g/mol) -> product P (34 g/mol), irreversible, with the rate constant k = 20 m^3/(mol s), released heat 3000 R per mole
  const auto make_model = [&](double k = 20.0) {
    std::vector<chemistry::thermo::SpeciesData> data{species_data("F", 0.002, 0.0, "F"), species_data("O", 0.032, 0.0, "O"), species_data("P", 0.034, -3000.0, "P")};
    chemistry::kinetics::ReactionSpec reaction;
    reaction.reactants = {{"F", 1.0}, {"O", 1.0}};
    reaction.products = {{"P", 1.0}};
    reaction.a = k;
    reaction.reversible = false;
    return reacting::Model(chemistry::kinetics::Mechanism(data, {reaction}, pluss::series::make({300.0}).to(f64)));
  };
  const std::int64_t cells = 6;
  const auto grid = spatial::make_periodic_grid({cells}, {ScalarQuantity<common::Length>::from_si(1.0 / 6.0)});
  const std::vector<double> molar = {0.002, 0.032, 0.034};
  // the mass fractions F 0.05, O 0.80, P 0.15 in every cell
  const auto fractions = [&](double f = 0.05, double o = 0.80, double p = 0.15) {
    return pluss::series::make({f, o, p}, {3, 1}).to(f64).mul(pluss::series::ones({1, cells}, f64));
  };
  // the state of density 0.7 kg/m^3 moving at 12 m/s at the temperature t, with the given fractions
  const auto start = [&](const reacting::Model &model, const pluss::Series &t, const pluss::Series &y) {
    return reacting::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({cells}, 0.7, f64)),
                               SeriesQuantity<common::Speed>::from_si(pluss::series::full({1, cells}, 12.0, f64)),
                               SeriesQuantity<common::Temperature>::from_si(t), y, grid, model);
  };
  const auto uniform = [&](double t) { return pluss::series::full({cells}, t, f64); };
  // the mixture gas constant R_u sum(Y_k / M_k) of the fractions y (species along the first axis)
  const auto mixture_r = [&](const pluss::Series &y) {
    const auto inv = pluss::series::make({1.0 / 0.002, 1.0 / 0.032, 1.0 / 0.034}).to(f64).reshape({3, 1});
    return y.mul(inv).sum(0, false).mul(ru);
  };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto model = make_model();
  const auto s = start(model, uniform(1200.0), fractions());
  for (const double rtol : {1e-6, 1e-10}) {
    common::stiff::Options options;
    options.rtol = rtol;
    const auto r = reacting::react(s, grid, seconds(0.01), model, options);
    out.writeln("rtol =", rtol, " steps =", r.steps, " rejected =", r.rejected, " rhs evaluations =", r.rhs_evaluations, " jacobians =", r.jacobian_evaluations);
  }
}
```

Output

```text
rtol = 1.000e-06  steps = 92  rejected = 0  rhs evaluations = 1012  jacobians = 92
rtol = 1.000e-10  steps = 1908  rejected = 0  rhs evaluations = 20988  jacobians = 1908
```
<!-- /example -->

### Example 5

A width that is not positive is refused.

<!-- example: natsci/reference/gasreacting/react_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace reacting = pluss::subsp::natsci::physics::fluids::gas::reacting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace reacting = gas::reacting;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const double ru = 8.314462618;  // J/(mol K)
  // a species with a constant heat capacity of 3.5 R, and the heat of formation a6 R (a6 in kelvin)
  const auto species_data = [](const char *name, double mass, double a6, const char *element) {
    chemistry::thermo::SpeciesData value;
    value.name = name;
    value.composition = {{element, 1.0}};
    value.molar_mass = mass;
    value.t_min = 200.0;
    value.t_mid = 1000.0;
    value.t_max = 5000.0;
    value.low = {3.5, 0.0, 0.0, 0.0, 0.0, a6, 0.0};
    value.high = value.low;
    return value;
  };
  // fuel F (2 g/mol) + oxidizer O (32 g/mol) -> product P (34 g/mol), irreversible, with the rate constant k = 20 m^3/(mol s), released heat 3000 R per mole
  const auto make_model = [&](double k = 20.0) {
    std::vector<chemistry::thermo::SpeciesData> data{species_data("F", 0.002, 0.0, "F"), species_data("O", 0.032, 0.0, "O"), species_data("P", 0.034, -3000.0, "P")};
    chemistry::kinetics::ReactionSpec reaction;
    reaction.reactants = {{"F", 1.0}, {"O", 1.0}};
    reaction.products = {{"P", 1.0}};
    reaction.a = k;
    reaction.reversible = false;
    return reacting::Model(chemistry::kinetics::Mechanism(data, {reaction}, pluss::series::make({300.0}).to(f64)));
  };
  const std::int64_t cells = 6;
  const auto grid = spatial::make_periodic_grid({cells}, {ScalarQuantity<common::Length>::from_si(1.0 / 6.0)});
  const std::vector<double> molar = {0.002, 0.032, 0.034};
  // the mass fractions F 0.05, O 0.80, P 0.15 in every cell
  const auto fractions = [&](double f = 0.05, double o = 0.80, double p = 0.15) {
    return pluss::series::make({f, o, p}, {3, 1}).to(f64).mul(pluss::series::ones({1, cells}, f64));
  };
  // the state of density 0.7 kg/m^3 moving at 12 m/s at the temperature t, with the given fractions
  const auto start = [&](const reacting::Model &model, const pluss::Series &t, const pluss::Series &y) {
    return reacting::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({cells}, 0.7, f64)),
                               SeriesQuantity<common::Speed>::from_si(pluss::series::full({1, cells}, 12.0, f64)),
                               SeriesQuantity<common::Temperature>::from_si(t), y, grid, model);
  };
  const auto uniform = [&](double t) { return pluss::series::full({cells}, t, f64); };
  // the mixture gas constant R_u sum(Y_k / M_k) of the fractions y (species along the first axis)
  const auto mixture_r = [&](const pluss::Series &y) {
    const auto inv = pluss::series::make({1.0 / 0.002, 1.0 / 0.032, 1.0 / 0.034}).to(f64).reshape({3, 1});
    return y.mul(inv).sum(0, false).mul(ru);
  };
  const auto model = make_model();
  const auto s = start(model, uniform(1200.0), fractions());
  try {
    reacting::react(s, grid, seconds(0.0), model);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::reacting::react: width must be finite and positive
```
<!-- /example -->

## See Also

- [`gas::reacting::source_rate`](source_rate.md) is the rate that is integrated.
- [`gas::reacting::temperature`](temperature.md) reads the temperature after the step.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="source_rate.html">
    <span class="label">Previous</span>
    <span class="title">source_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
