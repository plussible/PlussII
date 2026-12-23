# `reacting::velocity`

[Back to Compressible reacting flow](../gasreacting.md)

The velocity of the gas.

## Signature

```cpp
common::SeriesQuantity<common::Speed> gas::reacting::velocity(
    const gas::reacting::State& state,
    const spatial::PeriodicGrid& grid);
```

## What It Does

The momentum density divided by the density, {math}`\mathbf u = \rho\mathbf u/\rho`, with the component axis before the spatial axes, in m/s. It is unchanged by the chemistry, which does not change the momentum.

## Parameters

`state`
: The `gas::reacting::State`: the density, momentum density, total energy density and the partial density of every species.

`grid`
: The `spatial::PeriodicGrid` the cells lie on; it fixes how many spatial axes there are, and so where the species axis sits (just before them).

## Returns

A `common::SeriesQuantity<common::Speed>` of shape {math}`[d, \ldots]`.

## Errors

Raises `pluss::Error` (message beginning `natsci::fluids::gas::reacting`) when the state does not have the layout of the grid.

## Practical Examples

### Example 1

The velocity of a state built at 12 m/s is 12 m/s in every cell.

<!-- example: natsci/reference/gasreacting/velocity_1.cpp -->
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
  out.writeln("shape =", reacting::velocity(s, grid).si_value().sizes(), " velocity =", flat(reacting::velocity(s, grid).si_value()));
}
```

Output

```text
shape = [1, 6]  velocity = [12.000, 12.000, 12.000, 12.000, 12.000, 12.000]
```
<!-- /example -->

### Example 2

The chemistry leaves the velocity alone: after a step with heat release the velocity is the same.

<!-- example: natsci/reference/gasreacting/velocity_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto model = make_model();
  const auto s = start(model, uniform(1200.0), fractions());
  const auto r = reacting::react(s, grid, seconds(0.01), model);
  out.writeln("velocity before =", flat(reacting::velocity(s, grid).si_value().select(1, 0)), " after =", flat(reacting::velocity(r.state, grid).si_value().select(1, 0)));
}
```

Output

```text
velocity before = [12.000000]  after = [12.000000]
```
<!-- /example -->

### Example 3

A velocity that varies along the grid is read back cell by cell.

<!-- example: natsci/reference/gasreacting/velocity_3.cpp -->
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
  const auto u = pluss::series::arange(0, cells, 1, f64).mul(10.0).sub(25.0).unsqueeze(0);
  const auto s = reacting::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({cells}, 0.7, f64)), SeriesQuantity<common::Speed>::from_si(u),
                                     SeriesQuantity<common::Temperature>::from_si(uniform(1200.0)), fractions(), grid, model);
  out.writeln("velocity in =", flat(u), " out =", flat(reacting::velocity(s, grid).si_value()));
}
```

Output

```text
velocity in = [-25.000, -15.000, -5.000, 5.000, 15.000, 25.000]  out = [-25.000, -15.000, -5.000, 5.000, 15.000, 25.000]
```
<!-- /example -->

## See Also

- [`gas::reacting::primitive`](primitive.md) builds a state from the temperature.
- [`gas::species::make`](../gasspecies/make.md) is the mixture state without chemistry.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mass_fractions.html">
    <span class="label">Previous</span>
    <span class="title">mass_fractions</span>
  </a>
  <a class="next-link" href="temperature.html">
    <span class="label">Next</span>
    <span class="title">temperature</span>
  </a>
</div>
<!-- apiref:nav:end -->
