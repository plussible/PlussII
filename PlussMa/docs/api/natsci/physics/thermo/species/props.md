# `thermo::props`

[Back to Species thermodynamics](../species.md)

Molar heat capacity, enthalpy, entropy and Gibbs energy of ideal-gas species from seven-coefficient polynomials.

## Signature

```cpp
thermo::MolarProps thermo::props(
    const thermo::Nasa7& model,
    const common::TemperaturePoint<pluss::Series>& temperature);
```

## What It Does

Evaluates the NASA seven-coefficient polynomials of every species of `model` at every temperature. With {math}`R` the molar gas constant, each species has two coefficient sets, one below its midpoint temperature and one above it,

```{math}
\frac{c_p}{R} = a_0 + a_1 T + a_2 T^2 + a_3 T^3 + a_4 T^4, \qquad \frac{h}{RT} = a_0 + \frac{a_1}{2}T + \frac{a_2}{3}T^2 + \frac{a_3}{4}T^3 + \frac{a_4}{5}T^4 + \frac{a_5}{T},
```

```{math}
\frac{s}{R} = a_0 \ln T + a_1 T + \frac{a_2}{2}T^2 + \frac{a_3}{3}T^3 + \frac{a_4}{4}T^4 + a_6, \qquad g = h - T s.
```

The temperature keeps all its axes and a species axis is added last, so one call gives a whole grid of states for all species. A `thermo::Nasa7` model is built from a list of `thermo::SpeciesData` (name, composition, molar mass in kg/mol, the lowest, middle and highest temperatures, and the two coefficient sets `low` and `high`). Temperatures outside the species range are extrapolated with the nearest polynomial; `model.check(temperature)` raises an error for them instead.

`thermo::MolarProps` with fields:

| Field | Type | Meaning |
|---|---|---|
| `cp` | `SeriesQuantity<MolarGasConstant>` | The heat capacity at constant pressure, J/(mol K). |
| `h` | `SeriesQuantity<MolarEnergy>` | The enthalpy, J/mol. |
| `s` | `SeriesQuantity<MolarGasConstant>` | The entropy at the standard pressure, J/(mol K). |
| `g` | `SeriesQuantity<MolarEnergy>` | The Gibbs energy `h - T s`, J/mol. |

Each field has the shape of the temperature with a final axis for the species.

## Parameters

`model`
: The species polynomials.

`temperature`
: The temperatures, a `TemperaturePoint<Series>` of any shape.

## Returns

A `thermo::MolarProps`.

## Errors

None are raised for a finite temperature; the polynomials extrapolate outside the range of the species. Call `model.check(temperature)` first to enforce the range.

## Practical Examples

### Example 1

Nitrogen at 300, 1000 and 2000 K: the heat capacity rises as the molecule begins to vibrate. The high-temperature polynomial evaluated by hand with `Series` arithmetic agrees with the call at 2000 K, where it applies, and to `1e-4` at 1000 K, where the two coefficient sets meet; at 300 K the call uses the low set, so the two differ.

<!-- example: natsci/reference/species/props_1.cpp -->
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
  const auto t = pluss::make_series({300.0, 1000.0, 2000.0});
  const auto p = thermo::props(model, TemperaturePoint<pluss::Series>::from_si(t));
  const auto cp = p.cp.si_value().reshape({3});
  out.writeln("cp (J/(mol K)) =", cp.items<double>());
  // cp / R = a0 + a1 T + ... + a4 T^4 with the low set at 300 K and 1000 K, the high set at 2000 K
  const auto hi = t.pow(2.0).mul(-5.68476000e-7).add(t.mul(1.48797680e-3)).add(2.92664000).add(t.pow(3.0).mul(1.00970380e-10)).add(t.pow(4.0).mul(-6.75335100e-15)).mul(8.31446261815324);
  out.writeln("high set by hand (J/(mol K)) =", hi.items<double>(), " (the third value applies at 2000 K)");
}
```

Output

```text
cp (J/(mol K)) = [29.0755, 32.7619, 35.9883]
high set by hand (J/(mol K)) = [27.6418, 32.7620, 35.9883]  (the third value applies at 2000 K)
```
<!-- /example -->

### Example 2

Two species on a grid of temperatures: the shape is `[temperatures, species]`, and the Gibbs energy is `h - T s` everywhere.

<!-- example: natsci/reference/species/props_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  thermo::SpeciesData n2;
  n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
  n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  thermo::SpeciesData o2;
  o2.name = "O2"; o2.composition = {{"O", 2.0}}; o2.molar_mass = 0.0319988; o2.t_min = 300.0; o2.t_mid = 1000.0; o2.t_max = 5000.0;
  o2.low = {3.78245636, -2.99673416e-3, 9.84730201e-6, -9.68129509e-9, 3.24372837e-12, -1.06394356e3, 3.65767573};
  o2.high = {3.28253784, 1.48308754e-3, -7.57966669e-7, 2.09470555e-10, -2.16717794e-14, -1.08845772e3, 5.45323129};
  const thermo::Nasa7 model({n2, o2}, pluss::make_series({300.0}));
  const auto t = pluss::make_series({400.0, 800.0, 1500.0});
  const auto p = thermo::props(model, TemperaturePoint<pluss::Series>::from_si(t));
  out.writeln("shape of cp =", p.cp.si_value().sizes());
  const auto gap = p.g.si_value().sub(p.h.si_value().sub(p.s.si_value().mul(t.unsqueeze(-1)))).abs().amax();
  out.writeln("largest |g - (h - T s)| =", gap.item<double>(), " J/mol");
}
```

Output

```text
shape of cp = [3, 2]
largest |g - (h - T s)| = 5.821e-11  J/mol
```
<!-- /example -->

### Example 3

Continuity at the midpoint of the ranges, 1000 K: the low and the high coefficient sets agree there to a fraction of a percent, so the two sides of 1000 K differ by very little.

<!-- example: natsci/reference/species/props_3.cpp -->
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
  const auto p = thermo::props(model, TemperaturePoint<pluss::Series>::from_si(pluss::make_series({999.999, 1000.001})));
  const auto cp = p.cp.si_value().reshape({2}).items<double>();
  const auto h = p.h.si_value().reshape({2}).items<double>();
  out.writeln("cp just below and above 1000 K =", cp);
  out.writeln("h just below and above 1000 K =", h);
}
```

Output

```text
cp just below and above 1000 K = [32.7619, 32.7620]
h just below and above 1000 K = [21469.8324, 21469.8928]
```
<!-- /example -->

## See Also

- [`thermo::mass_props`](mass_props.md) converts the result to a mass basis.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="mass_props.html">
    <span class="label">Next</span>
    <span class="title">mass_props</span>
  </a>
</div>
<!-- apiref:nav:end -->
