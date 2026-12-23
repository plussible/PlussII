# `reacting::from_conserved`

[Back to Compressible reacting flow](../gasreacting.md)

A reacting state from the conserved variables.

## Signature

```cpp
gas::reacting::State gas::reacting::from_conserved(
    const common::SeriesQuantity<gas::Density>& density,
    const common::SeriesQuantity<gas::MomDensity>& momentum,
    const common::SeriesQuantity<gas::EnergyDensity>& energy,
    const common::SeriesQuantity<gas::Density>& partial_density,
    const spatial::PeriodicGrid& grid,
    const gas::reacting::Model& model);
```

## What It Does

Builds the state from what the flow carries: the density, the momentum density, the total energy density and the partial densities. Use it to restart from stored data or to build a state from the output of a flow solver; the state must be physical, with a temperature in the range of the data and a positive pressure. The partial densities must add to the density.

## Parameters

`density`
: The density in kg/m³.

`momentum`
: The momentum density in kg/(m² s), with the component axis before the spatial axes.

`energy`
: The total energy density in J/m³.

`partial_density`
: The partial density of every species in kg/m³, with the species axis before the spatial axes; they add to the density.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`model`
: The `gas::reacting::Model` of the mixture: the reaction mechanism with the species' thermodynamic data, the ideal-gas relations built from it, and the floors `density_floor` and `pressure_floor`, both 1e-12 by default. It is built from a `chemistry::kinetics::Mechanism`; the reactions must conserve mass with the molar masses of the species.

## Returns

A `gas::reacting::State`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::reacting`) when the layouts differ, a partial density is negative or they do not add to the density, the temperature lies outside the range of the data, or the state is below the floors.

## Practical Examples

### Example 1

The conserved variables of a state, given back: the state is the same, and so are its temperature and pressure.

<!-- example: natsci/reference/gasreacting/from_conserved_1.cpp -->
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
  const auto again = reacting::from_conserved(s.density(), s.momentum(), s.energy(), s.partial_density(), grid, model);
  out.writeln("temperature =", flat(reacting::temperature(again, grid, model).si_value().select(0, 0))[0], " pressure =", flat(reacting::pressure(again, grid, model).si_value().select(0, 0))[0]);
  out.writeln("largest difference of the energy density =", flat(again.energy().si_value().sub(s.energy().si_value()).abs().amax())[0]);
}
```

Output

```text
temperature = 1200.000  pressure = 380019.850
largest difference of the energy density = 0.000
```
<!-- /example -->

### Example 2

A state built by hand: cold gas at rest in which the energy is the internal energy {math}`\sum_k\rho_k R_k(2.5 T + a_6)` of the species, with {math}`a_6 = 0` for the fuel and the oxidizer; the temperature comes out as 300 K.

<!-- example: natsci/reference/gasreacting/from_conserved_2.cpp -->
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
  const auto rho = pluss::series::full({cells}, 0.7, f64);
  const auto y = fractions(0.05, 0.95, 0.0);
  const auto partial = y.mul(rho.unsqueeze(0));
  const auto energy = mixture_r(y).mul(2.5 * 300.0).mul(rho);
  const auto s = reacting::from_conserved(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({1, cells}, f64)),
                                          SeriesQuantity<gas::EnergyDensity>::from_si(energy), SeriesQuantity<gas::Density>::from_si(partial), grid, model);
  out.writeln("temperature =", flat(reacting::temperature(s, grid, model).si_value()));
}
```

Output

```text
temperature = [300.000, 300.000, 300.000, 300.000, 300.000, 300.000]
```
<!-- /example -->

### Example 3

The state after a chemical step is the state of the same conserved variables with other partial densities: the density, momentum density and energy density are unchanged.

<!-- example: natsci/reference/gasreacting/from_conserved_3.cpp -->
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
  const auto r = reacting::react(s, grid, seconds(0.001), model);
  const auto again = reacting::from_conserved(r.state.density(), r.state.momentum(), r.state.energy(), r.state.partial_density(), grid, model);
  out.writeln("temperature before =", flat(reacting::temperature(s, grid, model).si_value().select(0, 0))[0], " after =", flat(reacting::temperature(again, grid, model).si_value().select(0, 0))[0]);
}
```

Output

```text
temperature before = 1200.000  after = 1524.549
```
<!-- /example -->

### Example 4

Partial densities that do not add to the density are refused.

<!-- example: natsci/reference/gasreacting/from_conserved_4.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto model = make_model();
  const auto s = start(model, uniform(1200.0), fractions());
  try {
    reacting::from_conserved(s.density(), s.momentum(), s.energy(), SeriesQuantity<gas::Density>::from_si(s.partial_density().si_value().mul(0.9)), grid, model);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::fluids::gas::reacting::from_conserved: species partial densities must sum to total density in every cell
```
<!-- /example -->

## See Also

- [`gas::reacting::primitive`](primitive.md) builds a state from the temperature.
- [`gas::species::make`](../gasspecies/make.md) is the mixture state without chemistry.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="primitive.html">
    <span class="label">Previous</span>
    <span class="title">primitive</span>
  </a>
  <a class="next-link" href="mass_fractions.html">
    <span class="label">Next</span>
    <span class="title">mass_fractions</span>
  </a>
</div>
<!-- apiref:nav:end -->
