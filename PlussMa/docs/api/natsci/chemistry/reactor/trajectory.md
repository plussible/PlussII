# `reactor::trajectory`

[Back to Reactor paths](../reactor.md)

The states of a reacting vessel at a list of times.

## Signature

```cpp
pluss::Series reactor::trajectory(
    const kinetics::Mechanism& m,
    const pluss::Series& y0,
    const std::vector<double>& times,
    bool adiabatic = true,
    const stiff::Options& options = {});

pluss::Series reactor::trajectory(
    const kinetics::Mechanism& m,
    const pluss::Series& y0,
    const pluss::Series& times,
    bool adiabatic = true,
    const stiff::Options& options = {});
```

## What It Does

Integrates the closed, rigid vessel of the mechanism `m` from the state `y0` with a stiff integrator and returns the state at every time asked for. The state is the temperature followed by the species concentrations, as built by `reactor::make_state`. Pass the times as a `std::vector<double>` or as a rank-one `Series`; both forms run the same integration and give the same states. Use `reactor::max_slope_time` on the temperature path to find an ignition delay.

## Parameters

`m`
: The mechanism: species, thermodynamic data and reactions.

`y0`
: The starting state, shaped `[..., 1 + species]` with the temperature first. Leading axes are independent vessels run side by side.

`times`
: The times at which the state is wanted, increasing, in seconds, starting at the time of `y0`. A `std::vector<double>` or a rank-one `Series`.

`adiabatic`
: True (the default) lets the temperature follow the heat of reaction. False holds it at its starting value.

`options`
: Tolerances and step limits of the stiff integrator.

## Returns

A `Series` shaped `[len(times), ..., 1 + species]`: the state at each time.

## Errors

`pluss::Error` if `y0` does not fit the mechanism, if a concentration is negative, or, in the `Series` form, if `times` is not rank one.

## Practical Examples

### Example 1

Times as a vector, in an isothermal vessel.

<!-- example: natsci/reference/reactor/trajectory_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chem = pluss::ma::natsci::chemistry;
namespace kin = chem::kinetics;
namespace rx = chem::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// A toy dissociation X2 -> 2 X with constant heat capacities (SI units: m, mol, s, J).
static std::vector<chem::thermo::SpeciesData> species() {
  chem::thermo::SpeciesData x2, x;
  x2.name = "X2"; x2.composition = {{"X", 2}}; x2.molar_mass = 0.040;
  x2.t_min = 200; x2.t_mid = 1000; x2.t_max = 5000;
  x2.low = x2.high = {3.5, 0, 0, 0, 0, 0.0, 0.0};
  x.name = "X"; x.composition = {{"X", 1}}; x.molar_mass = 0.020;
  x.t_min = 200; x.t_mid = 1000; x.t_max = 5000;
  x.low = x.high = {2.5, 0, 0, 0, 0, 6000.0, 2.0};
  return {x2, x};
}
static std::vector<kin::ReactionSpec> reactions() {
  kin::ReactionSpec r;
  r.reactants = {{"X2", 1}};
  r.products = {{"X", 2}};
  r.a = 1e8; r.b = 0.0; r.ea = 100000.0;
  return {r};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const kin::Mechanism m(species(), reactions(), vec({300.0}));
  // pure X2 at 1 atm in a vessel at each of the given temperatures
  const auto start = [&](const pluss::Series &temperature) {
    const auto c = temperature.reciprocal().mul(101325.0 / 8.31446261815324);
    return rx::make_state(temperature, c.unsqueeze(-1).unite(std::vector<pluss::Series>{c.mul(0.0).unsqueeze(-1)}, -1));
  };
  // times as a std::vector<double>: an isothermal vessel at 2000 K
  const auto y0 = start(vec({2000.0}));
  const std::vector<double> times{0.0, 1e-6, 1e-5, 1e-4, 1e-3};
  const auto path = rx::trajectory(m, y0, times, false);
  out.writeln("shape [times, vessels, 1 + species] ", path.sizes()[0], " x ", path.sizes()[1], " x ", path.sizes()[2]);
  out.writeln("c(X2) (mol/m^3) ", path.select(-1, 1));
  out.writeln("c(X)  (mol/m^3) ", path.select(-1, 2));
}
```

Output

```text
shape [times, vessels, 1 + species] 5 x 1 x 3
c(X2) (mol/m^3) [[6.0933], [4.7716], [0.5334], [0.0090], [0.0090]]
c(X)  (mol/m^3) [[0.0000], [2.6435], [11.1197], [12.1686], [12.1686]]
```
<!-- /example -->

### Example 2

The same times as a Series give the same path.

<!-- example: natsci/reference/reactor/trajectory_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chem = pluss::ma::natsci::chemistry;
namespace kin = chem::kinetics;
namespace rx = chem::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// A toy dissociation X2 -> 2 X with constant heat capacities (SI units: m, mol, s, J).
static std::vector<chem::thermo::SpeciesData> species() {
  chem::thermo::SpeciesData x2, x;
  x2.name = "X2"; x2.composition = {{"X", 2}}; x2.molar_mass = 0.040;
  x2.t_min = 200; x2.t_mid = 1000; x2.t_max = 5000;
  x2.low = x2.high = {3.5, 0, 0, 0, 0, 0.0, 0.0};
  x.name = "X"; x.composition = {{"X", 1}}; x.molar_mass = 0.020;
  x.t_min = 200; x.t_mid = 1000; x.t_max = 5000;
  x.low = x.high = {2.5, 0, 0, 0, 0, 6000.0, 2.0};
  return {x2, x};
}
static std::vector<kin::ReactionSpec> reactions() {
  kin::ReactionSpec r;
  r.reactants = {{"X2", 1}};
  r.products = {{"X", 2}};
  r.a = 1e8; r.b = 0.0; r.ea = 100000.0;
  return {r};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const kin::Mechanism m(species(), reactions(), vec({300.0}));
  // pure X2 at 1 atm in a vessel at each of the given temperatures
  const auto start = [&](const pluss::Series &temperature) {
    const auto c = temperature.reciprocal().mul(101325.0 / 8.31446261815324);
    return rx::make_state(temperature, c.unsqueeze(-1).unite(std::vector<pluss::Series>{c.mul(0.0).unsqueeze(-1)}, -1));
  };
  // the same times as a Series: the same path, to the last digit
  const auto y0 = start(vec({2000.0}));
  const auto times = vec({0.0, 1e-6, 1e-5, 1e-4, 1e-3});
  const auto path = rx::trajectory(m, y0, times, false);
  out.writeln("c(X2) (mol/m^3) ", path.select(-1, 1));
  out.writeln("c(X)  (mol/m^3) ", path.select(-1, 2));
  out.writeln("largest difference from the vector form ", path.sub(rx::trajectory(m, y0, std::vector<double>{0.0, 1e-6, 1e-5, 1e-4, 1e-3}, false)).abs().amax());
}
```

Output

```text
c(X2) (mol/m^3) [[6.0933], [4.7716], [0.5334], [0.0090], [0.0090]]
c(X)  (mol/m^3) [[0.0000], [2.6435], [11.1197], [12.1686], [12.1686]]
largest difference from the vector form 0.0000
```
<!-- /example -->

### Example 3

Adiabatic and isothermal paths of three vessels at once.

<!-- example: natsci/reference/reactor/trajectory_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chem = pluss::ma::natsci::chemistry;
namespace kin = chem::kinetics;
namespace rx = chem::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// A toy dissociation X2 -> 2 X with constant heat capacities (SI units: m, mol, s, J).
static std::vector<chem::thermo::SpeciesData> species() {
  chem::thermo::SpeciesData x2, x;
  x2.name = "X2"; x2.composition = {{"X", 2}}; x2.molar_mass = 0.040;
  x2.t_min = 200; x2.t_mid = 1000; x2.t_max = 5000;
  x2.low = x2.high = {3.5, 0, 0, 0, 0, 0.0, 0.0};
  x.name = "X"; x.composition = {{"X", 1}}; x.molar_mass = 0.020;
  x.t_min = 200; x.t_mid = 1000; x.t_max = 5000;
  x.low = x.high = {2.5, 0, 0, 0, 0, 6000.0, 2.0};
  return {x2, x};
}
static std::vector<kin::ReactionSpec> reactions() {
  kin::ReactionSpec r;
  r.reactants = {{"X2", 1}};
  r.products = {{"X", 2}};
  r.a = 1e8; r.b = 0.0; r.ea = 100000.0;
  return {r};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const kin::Mechanism m(species(), reactions(), vec({300.0}));
  // pure X2 at 1 atm in a vessel at each of the given temperatures
  const auto start = [&](const pluss::Series &temperature) {
    const auto c = temperature.reciprocal().mul(101325.0 / 8.31446261815324);
    return rx::make_state(temperature, c.unsqueeze(-1).unite(std::vector<pluss::Series>{c.mul(0.0).unsqueeze(-1)}, -1));
  };
  // adiabatic (the default): the dissociation takes heat, so the vessel cools as it goes; three vessels run as lanes
  const auto y0 = start(vec({1800.0, 2200.0, 2600.0}));
  const auto times = vec({0.0, 1e-5, 1e-4, 1e-3});
  const auto adiabatic = rx::trajectory(m, y0, times);
  const auto isothermal = rx::trajectory(m, y0, times, false);
  out.writeln("temperature of each vessel, adiabatic  ", adiabatic.select(-1, 0).select(0, 3));
  out.writeln("temperature of each vessel, isothermal ", isothermal.select(-1, 0).select(0, 3));
}
```

Output

```text
temperature of each vessel, adiabatic  [809.1349, 834.0684, 857.1495]
temperature of each vessel, isothermal [1800.0000, 2200.0000, 2600.0000]
```
<!-- /example -->

### Example 4

Times that are not rank one are rejected.

<!-- example: natsci/reference/reactor/trajectory_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chem = pluss::ma::natsci::chemistry;
namespace kin = chem::kinetics;
namespace rx = chem::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// A toy dissociation X2 -> 2 X with constant heat capacities (SI units: m, mol, s, J).
static std::vector<chem::thermo::SpeciesData> species() {
  chem::thermo::SpeciesData x2, x;
  x2.name = "X2"; x2.composition = {{"X", 2}}; x2.molar_mass = 0.040;
  x2.t_min = 200; x2.t_mid = 1000; x2.t_max = 5000;
  x2.low = x2.high = {3.5, 0, 0, 0, 0, 0.0, 0.0};
  x.name = "X"; x.composition = {{"X", 1}}; x.molar_mass = 0.020;
  x.t_min = 200; x.t_mid = 1000; x.t_max = 5000;
  x.low = x.high = {2.5, 0, 0, 0, 0, 6000.0, 2.0};
  return {x2, x};
}
static std::vector<kin::ReactionSpec> reactions() {
  kin::ReactionSpec r;
  r.reactants = {{"X2", 1}};
  r.products = {{"X", 2}};
  r.a = 1e8; r.b = 0.0; r.ea = 100000.0;
  return {r};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const kin::Mechanism m(species(), reactions(), vec({300.0}));
  // pure X2 at 1 atm in a vessel at each of the given temperatures
  const auto start = [&](const pluss::Series &temperature) {
    const auto c = temperature.reciprocal().mul(101325.0 / 8.31446261815324);
    return rx::make_state(temperature, c.unsqueeze(-1).unite(std::vector<pluss::Series>{c.mul(0.0).unsqueeze(-1)}, -1));
  };
  // the times must be a rank-one Series
  const auto y0 = start(vec({2000.0}));
  try {
    (void)rx::trajectory(m, y0, pluss::series::make({{0.0, 1e-6}, {1e-5, 1e-4}}).to(pluss::ScalarType::Float64));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: reactor::trajectory: times must be a rank-one Series
```
<!-- /example -->

## See Also

- [`reactor::max_slope_time`](max_slope_time.md)
