# `reacting::primitive`

[Back to Compressible reacting flow](../gasreacting.md)

A reacting state from density, velocity, temperature and mass fractions.

## Signature

```cpp
gas::reacting::State gas::reacting::primitive(
    const common::SeriesQuantity<gas::Density>& density,
    const common::SeriesQuantity<common::Speed>& velocity,
    const common::SeriesQuantity<common::Temperature>& temperature,
    const Series& mass_fractions,
    const spatial::PeriodicGrid& grid,
    const gas::reacting::Model& model);
```

## What It Does

Builds the conserved state from the variables that are measured: the density, the velocity, the temperature and the composition. The internal energy follows from the species' thermodynamic data at that temperature and composition, so the total energy density is {math}`\rho(u(T, Y) + \tfrac12|\mathbf u|^2)`, and the partial densities are {math}`\rho Y_k`. Use it for an initial condition; use [`gas::reacting::from_conserved`](from_conserved.md) when the conserved variables are known. The velocity has the component axis first: for a one-dimensional grid of n cells it has the shape {math}`[1, n]`; the mass fractions have the species axis first, {math}`[k, n]`.

## Parameters

`density`
: The density, in kg/m³, one value for every cell.

`velocity`
: The velocity, in m/s, with the component axis before the spatial axes.

`temperature`
: The temperature, in K, one value for every cell; it must lie in the range of the thermodynamic data of the species.

`mass_fractions`
: The mass fraction of every species, non-negative and adding to 1 in every cell.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

`model`
: The `gas::reacting::Model` of the mixture: the reaction mechanism with the species' thermodynamic data, the ideal-gas relations built from it, and the floors `density_floor` and `pressure_floor`, both 1e-12 by default. It is built from a `chemistry::kinetics::Mechanism`; the reactions must conserve mass with the molar masses of the species.

## Returns

A `gas::reacting::State`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::reacting`, or `natsci::chemistry::ideal_gas` or `natsci::thermo` for a composition or a temperature that the thermodynamic data refuse) when the fields do not share one layout, the fractions are negative or do not add to one, the temperature lies outside the range of the thermodynamic data, or the state is below the density or pressure floor.

## Practical Examples

### Example 1

A mixture of fuel, oxidizer and product at 1200 K and 0.7 kg/m³: the temperature and the velocity come back as given, and the pressure is {math}`\rho R T` with {math}`R = R_u\sum Y_k/M_k`.

<!-- example: natsci/reference/gasreacting/primitive_1.cpp -->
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
  const auto y = fractions();
  const auto s = start(model, uniform(1200.0), y);
  out.writeln("temperature =", flat(reacting::temperature(s, grid, model).si_value().select(0, 0)), " velocity =", flat(reacting::velocity(s, grid).si_value().select(1, 0)));
  out.writeln("pressure =", flat(reacting::pressure(s, grid, model).si_value().select(0, 0))[0], " rho R T =", flat(mixture_r(y).mul(0.7 * 1200.0).select(0, 0))[0]);
}
```

Output

```text
temperature = [1200.000]  velocity = [12.000]
pressure = 380019.850  rho R T = 380019.850
```
<!-- /example -->

### Example 2

The conserved variables the state holds: the momentum density is {math}`\rho u`, and the partial densities are {math}`\rho Y_k` and add to the density.

<!-- example: natsci/reference/gasreacting/primitive_2.cpp -->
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
  const auto s = start(model, uniform(1200.0), fractions());
  out.writeln("momentum density =", flat(s.momentum().si_value().select(1, 0)), " rho u =", 0.7 * 12.0);
  out.writeln("partial densities of cell 0 =", flat(s.partial_density().si_value().select(1, 0)), " sum =", flat(s.partial_density().si_value().sum(0, false).select(0, 0))[0]);
  out.writeln("total energy density of cell 0 =", flat(s.energy().si_value().select(0, 0))[0]);
}
```

Output

```text
momentum density = [8.4000]  rho u = 8.4000
partial densities of cell 0 = [0.0350, 0.5600, 0.1050]  sum = 0.7000
total energy density of cell 0 = 873068.9749
```
<!-- /example -->

### Example 3

A temperature that changes along the grid, from 400 to 2400 K: each cell gets its own energy, and the temperatures come back.

<!-- example: natsci/reference/gasreacting/primitive_3.cpp -->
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
  const auto t = pluss::series::arange(0, cells, 1, f64).mul(400.0).add(400.0);
  const auto s = start(model, t, fractions());
  out.writeln("temperature in =", flat(t));
  out.writeln("temperature out =", flat(reacting::temperature(s, grid, model).si_value()));
  out.writeln("total energy density =", flat(s.energy().si_value()));
}
```

Output

```text
temperature in = [400.00, 800.00, 1200.00, 1600.00, 2000.00, 2400.00]
temperature out = [400.00, 800.00, 1200.00, 1600.00, 2000.00, 2400.00]
total energy density = [239702.56, 556385.77, 873068.97, 1189752.18, 1506435.39, 1823118.60]
```
<!-- /example -->

### Example 4

Fractions that do not add to one, and a temperature below the range of the data (200 K to 5000 K), are refused.

<!-- example: natsci/reference/gasreacting/primitive_4.cpp -->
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
  try {
    start(model, uniform(1200.0), fractions(0.05, 0.80, 0.30));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    start(model, uniform(100.0), fractions());
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::chemistry::ideal_gas: mass fractions must sum to one in every lane
natsci::thermo: temperature must be inside the common NASA validity range [200.000000, 5000.000000] K
```
<!-- /example -->

## See Also

- [`gas::reacting::from_conserved`](from_conserved.md) builds the state from the conserved variables.
- [`gas::reacting::temperature`](temperature.md) reads the temperature back.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="from_conserved.html">
    <span class="label">Next</span>
    <span class="title">from_conserved</span>
  </a>
</div>
<!-- apiref:nav:end -->
