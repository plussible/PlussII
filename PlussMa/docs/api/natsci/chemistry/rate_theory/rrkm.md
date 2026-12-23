# `rt::rrkm`

[Back to Rate theory](../rate_theory.md)

The microcanonical rate constants of RRKM theory and the thermal population.

## Signature

```cpp
rt::Rrkm rt::rrkm(
    const pluss::Series& rho_reactant,
    const pluss::Series& rho_transition,
    std::int64_t threshold_cm,
    const pluss::Series& temperature);
```

## What It Does

The rate constant of a unimolecular reaction for molecules of one definite energy {math}`E`, in the theory of Rice, Ramsperger, Kassel and Marcus: {math}`k(E) = N^\ddagger(E - E_0)/(h\rho(E))`, where {math}`N^\ddagger` counts the states of the transition state up to the energy {math}`E - E_0` above its zero and {math}`\rho` is the density of states of the reactant. It also gives the thermal population {math}`f(E) = \rho(E)e^{-E/k_BT}/Q` and the reactant partition function {math}`Q`, so that the rate constant of a thermal sample follows by weighting ([`rt::high_pressure_limit`](high_pressure_limit.md), [`rt::strong_collision`](strong_collision.md), [`rt::master_equation`](master_equation.md)). The densities are those of [`rt::beyer_swinehart`](beyer_swinehart.md) on the same grid. They are counts of states at whole-number energies, so for a molecule of only a few oscillators they are sparse: a bin that holds no reactant state has the rate 0 and no population, and sums over the bins then miss part of the thermal distribution. Use enough oscillators (ten or more) that the density is smooth over the energies that matter, as it is in the molecules for which the theory is used.

`rt::Rrkm` with fields:

| Field | Type | Meaning |
|---|---|---|
| `energy_cm` | `pluss::Series` | The energies of the bins, 0, 1, 2, ... in cm⁻¹. |
| `rate` | `pluss::Series` | The rate constant {math}`k(E)` in s⁻¹ in each bin; 0 below the threshold. |
| `population` | `pluss::Series` | The thermal population {math}`f(E)` of each bin at each temperature; sums to 1. |
| `partition` | `pluss::Series` | The vibrational partition function {math}`Q` of the reactant (zero at its lowest level) on the grid. |
| `threshold_bins` | `double` | The threshold energy {math}`E_0` in cm⁻¹ as given. |

## Parameters

`rho_reactant`
: The density of states of the reactant, a `Series` of length `bins` (counts per 1 cm⁻¹).

`rho_transition`
: The density of states of the transition state without the reaction coordinate, of the same length and grid.

`threshold_cm`
: The threshold energy {math}`E_0` in whole cm⁻¹, from the zero-point level of the reactant to that of the transition state; from 0 to `bins - 1`.

`temperature`
: The temperatures in K, a `Series`; the population has a leading axis for each.

## Returns

A `rt::Rrkm`: `energy_cm` and `rate` have length `bins`, `population` has the shape of `temperature` with `bins` appended, `partition` the shape of `temperature`.

## Errors

Raises `pluss::Error` (message beginning `rrkm`) when the threshold is outside the grid or the two densities have different lengths.

## Practical Examples

### Example 1

A reactant of ten oscillators (153, 197, 241, 289, 337, 401, 463, 557, 659 and 773 cm⁻¹) and a transition state of nine (the 659 cm⁻¹ mode is the reaction coordinate) with a threshold of 4000 cm⁻¹: the rate is 0 below it and rises steeply with the energy.

<!-- example: natsci/reference/rate_theory/rrkm_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.sci(4));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  for (const int e : {3999, 4000, 4500, 5000, 6000, 8000})
    out.writeln("E =", e, " k(E) =", flat(r.rate.select(0, e))[0]);
}
```

Output

```text
E = 3999  k(E) = 0.0000e+00
E = 4000  k(E) = 4.4282e+07
E = 4500  k(E) = 3.8683e+08
E = 5000  k(E) = 1.9781e+09
E = 6000  k(E) = 1.4137e+10
E = 8000  k(E) = 1.1215e+11
```
<!-- /example -->

### Example 2

The partition function agrees with the closed form of [`rt::vibrational`](vibrational.md), and the population sums to 1.

<!-- example: natsci/reference/rate_theory/rrkm_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.fixed(8));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto q = rt::vibrational(pluss::series::make({153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}), pluss::series::zeros({}, f64).add(600.0));
  out.writeln("partition =", flat(r.partition)[0], " closed form =", q.item<double>(), " sum of population =", flat(r.population.sum())[0]);
}
```

Output

```text
partition = 347.81689860  closed form = 347.81689860  sum of population = 1.00000000
```
<!-- /example -->

### Example 3

The definition: {math}`k(E)` is the cumulative number of transition-state states, shifted by the threshold, divided by {math}`h` times the reactant density (counts per cm⁻¹ over {math}`c` in cm/s).

<!-- example: natsci/reference/rate_theory/rrkm_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.sci(4));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto cumulative = rho_t.cumsum(0, false);
  for (const int e : {4000, 5000, 7000}) {
    const double count = flat(cumulative.select(0, e - 4000))[0], density = flat(rho_r.select(0, e))[0];
    out.writeln("E =", e, " k =", flat(r.rate.select(0, e))[0], " N / (h rho) =", count * light / density);
  }
}
```

Output

```text
E = 4000  k = 4.4282e+07  N / (h rho) = 4.4282e+07
E = 5000  k = 1.9781e+09  N / (h rho) = 1.9781e+09
E = 7000  k = 4.7965e+10  N / (h rho) = 4.7965e+10
```
<!-- /example -->

### Example 4

Several temperatures at once: the population has a leading axis, and a higher temperature puts more of it above the threshold.

<!-- example: natsci/reference/rate_theory/rrkm_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.fixed(5));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({300.0, 600.0, 1000.0}));
  out.writeln("population shape =", r.population.sizes(), " partition =", flat(r.partition));
  out.writeln("population above the threshold =", flat(r.population.slice(1, 4000, 24000, 1).sum(1, false)));
}
```

Output

```text
population shape = [3, 24000]  partition = [11.54659, 347.81690, 11080.21434]
population above the threshold = [0.00008, 0.12527, 0.67600]
```
<!-- /example -->

### Example 5

A threshold beyond the grid, and two densities on different grids, are refused.

<!-- example: natsci/reference/rate_theory/rrkm_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  try {
    rt::rrkm(rho_r, rho_t, 9000, pluss::series::make({600.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    rt::rrkm(rho_r, rt::beyer_swinehart({500}, 4000), 2000, pluss::series::make({600.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: rrkm: the threshold must lie inside the grid and both densities share it
```
<!-- /example -->

## See Also

- [`rt::high_pressure_limit`](high_pressure_limit.md), [`rt::strong_collision`](strong_collision.md) and [`rt::master_equation`](master_equation.md) use the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="beyer_swinehart.html">
    <span class="label">Previous</span>
    <span class="title">beyer_swinehart</span>
  </a>
  <a class="next-link" href="high_pressure_limit.html">
    <span class="label">Next</span>
    <span class="title">high_pressure_limit</span>
  </a>
</div>
<!-- apiref:nav:end -->
