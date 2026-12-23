# `thermo::mass_props`

[Back to Species thermodynamics](../species.md)

The properties of species per kilogram.

## Signature

```cpp
template <QuantityRep MassRep>
thermo::MassProps thermo::mass_props(
    const thermo::Nasa7& model,
    const common::TemperaturePoint<pluss::Series>& temperature,
    const common::Quantity<thermo::MolarMass, MassRep>& molar_mass);
```

## What It Does

The molar properties of [`thermo::props`](props.md) divided by the molar mass, so that they are per kilogram: heat capacity and entropy in J/(kg K), enthalpy and Gibbs energy in J/kg. A scalar molar mass applies to one species; a series of one molar mass per species converts a model of several species.

`thermo::MassProps` with fields:

| Field | Type | Meaning |
|---|---|---|
| `cp` | `SeriesQuantity<SpecificHeat>` | The heat capacity at constant pressure, J/(kg K). |
| `h` | `SeriesQuantity<SpecificEnergy>` | The enthalpy, J/kg. |
| `s` | `SeriesQuantity<SpecificHeat>` | The entropy, J/(kg K). |
| `g` | `SeriesQuantity<SpecificEnergy>` | The Gibbs energy, J/kg. |

## Parameters

`model`
: The species polynomials.

`temperature`
: The temperatures, a `TemperaturePoint<Series>`.

`molar_mass`
: The molar mass in kg/mol, a scalar for one species or a series `[species]`; positive.

## Returns

A `thermo::MassProps`.

## Errors

Raises `pluss::Error` (message beginning `natsci::thermo::`) when a molar mass is not finite and positive.

## Practical Examples

### Example 1

Nitrogen: the heat capacity per kilogram at 300 K is `1039` J/(kg K), the molar value over the molar mass.

<!-- example: natsci/reference/species/mass_props_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.fixed(3));
  thermo::SpeciesData n2;
  n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
  n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  const thermo::Nasa7 model({n2}, pluss::make_series({300.0}));
  const auto t = TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 1000.0}));
  const auto mass = thermo::mass_props(model, t, ScalarQuantity<thermo::MolarMass>::from_si(0.0280134));
  const auto molar = thermo::props(model, t);
  out.writeln("cp per kg (J/(kg K)) =", mass.cp.si_value().reshape({2}).items<double>());
  out.writeln("molar cp over M      =", molar.cp.si_value().reshape({2}).div(0.0280134).items<double>());
}
```

Output

```text
cp per kg (J/(kg K)) = [1037.913, 1169.510]
molar cp over M      = [1037.913, 1169.510]
```
<!-- /example -->

### Example 2

Two species with one molar mass each: nitrogen and oxygen at 500 K. Both heat capacities per kilogram are near 1 kJ/(kg K), and oxygen's enthalpy is smaller per kilogram because its molecules are heavier.

<!-- example: natsci/reference/species/mass_props_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.fixed(3));
  thermo::SpeciesData n2;
  n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
  n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  thermo::SpeciesData o2;
  o2.name = "O2"; o2.composition = {{"O", 2.0}}; o2.molar_mass = 0.0319988; o2.t_min = 300.0; o2.t_mid = 1000.0; o2.t_max = 5000.0;
  o2.low = {3.78245636, -2.99673416e-3, 9.84730201e-6, -9.68129509e-9, 3.24372837e-12, -1.06394356e3, 3.65767573};
  o2.high = {3.28253784, 1.48308754e-3, -7.57966669e-7, 2.09470555e-10, -2.16717794e-14, -1.08845772e3, 5.45323129};
  const thermo::Nasa7 model({n2, o2}, pluss::make_series({300.0}));
  const auto t = TemperaturePoint<pluss::Series>::from_si(pluss::make_series({500.0}));
  const auto p = thermo::mass_props(model, t, SeriesQuantity<thermo::MolarMass>::from_si(pluss::make_series({0.0280134, 0.0319988})));
  out.writeln("cp (J/(kg K)) =", p.cp.si_value().reshape({2}).items<double>());
  out.writeln("h (kJ/kg)     =", p.h.si_value().reshape({2}).div(1000.0).items<double>());
}
```

Output

```text
cp (J/(kg K)) = [1057.918, 971.396]
h (kJ/kg)     = [211.384, 190.201]
```
<!-- /example -->

### Example 3

At a temperature where it is ideal the per-mass heat ratio follows from `cp` and `cp - Rs`. For nitrogen at 300 K it is close to 1.4, as `thermo::heat_ratio` shows.

<!-- example: natsci/reference/species/mass_props_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.fixed(4));
  thermo::SpeciesData n2;
  n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
  n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  const thermo::Nasa7 model({n2}, pluss::make_series({300.0}));
  const auto t = TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0}));
  const auto p = thermo::mass_props(model, t, ScalarQuantity<thermo::MolarMass>::from_si(0.0280134));
  const auto cp = ScalarQuantity<thermo::SpecificHeat>::from_si(p.cp.si_value().reshape({1}).items<double>()[0]);
  const auto cv = ScalarQuantity<thermo::SpecificHeat>::from_si(cp.si_value() - thermo::gas_const(ScalarQuantity<thermo::MolarMass>::from_si(0.0280134)).si_value());
  out.writeln("cp =", cp.si_value(), " J/(kg K), cv =", cv.si_value(), " J/(kg K), gamma =", thermo::heat_ratio(cp, cv).si_value());
}
```

Output

```text
cp = 1037.9134  J/(kg K), cv = 741.1103  J/(kg K), gamma = 1.4005
```
<!-- /example -->

### Example 4

A molar mass of zero is rejected.

<!-- example: natsci/reference/species/mass_props_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  thermo::SpeciesData n2;
  n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
  n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  const thermo::Nasa7 model({n2}, pluss::make_series({300.0}));
  try {
    thermo::mass_props(model, TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0})), ScalarQuantity<thermo::MolarMass>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::thermo::mass_props: molar mass must be finite and positive
```
<!-- /example -->

## See Also

- [`thermo::props`](props.md) gives the molar properties.
- [`thermo::gas_const`](../ideal_gas/gas_const.md) is the matching per-mass gas constant.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="props.html">
    <span class="label">Previous</span>
    <span class="title">props</span>
  </a>
</div>
<!-- apiref:nav:end -->
