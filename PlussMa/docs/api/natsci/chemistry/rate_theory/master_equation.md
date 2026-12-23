# `rt::master_equation`

[Back to Rate theory](../rate_theory.md)

The coarse-grained master equation of a weak-collision unimolecular reaction.

## Signature

```cpp
rt::MasterEquation rt::master_equation(
    const rt::Rrkm& r,
    std::int64_t grain_cm,
    double alpha_cm,
    int sinkhorn_iterations = 0);
```

## What It Does

Builds the operators of the master equation for the populations of energy grains of a molecule that reacts with the rates {math}`k(E)` and is activated and deactivated by collisions that move it down by {math}`\Delta E` with the exponential-down probability {math}`e^{-\Delta E/\alpha}`, {math}`\alpha` being the mean energy transferred per collision. The energy bins of [`rt::rrkm`](rrkm.md) are grouped into grains of `grain_cm` cm⁻¹; the collision probabilities are scaled so that the thermal population is stationary under collisions alone (detailed balance holds exactly). The result goes to [`rt::weak_collision`](weak_collision.md) to give the rate constant at each collision frequency.

`rt::MasterEquation` with fields:

| Field | Type | Meaning |
|---|---|---|
| `grain_energy` | `pluss::Series` | The centre energy of each grain in cm⁻¹. |
| `rate` | `pluss::Series` | The population-weighted rate constant {math}`k` of each grain in s⁻¹. |
| `population` | `pluss::Series` | The thermal population of each grain; sums to 1. |
| `coupling` | `pluss::Series` | The symmetric matrix {math}`F^{-1/2}\Phi F^{-1/2}` of collisional transfer between grains, with {math}`F` the populations; its product with {math}`\sqrt f` is {math}`\sqrt f`. |

## Parameters

`r`
: The `rt::Rrkm` for one temperature (a `Series` of one temperature given to [`rt::rrkm`](rrkm.md)).

`grain_cm`
: The width of a grain in cm⁻¹, at least 1; the number of grains is the number of bins divided by it, at least 2.

`alpha_cm`
: The mean energy transferred per downward collision in cm⁻¹, positive: about 100 to 400 for a bath gas of small molecules; a larger value gives a collision that is closer to the strong-collision limit.

`sinkhorn_iterations`
: Ignored; kept so that earlier calls compile. The scaling is solved to rounding.

## Returns

A `rt::MasterEquation`; the vectors have one entry per grain and `coupling` is a square matrix.

## Errors

Raises `pluss::Error` (message beginning `natsci: master_equation`) when `r` holds several temperatures, there are fewer than two grains, the grain is below 1 cm⁻¹, `alpha_cm` is not positive, or a grain holds no thermal population because the reactant has no states in it (a model of few oscillators has such gaps at low energy; use a wider grain or more oscillators).

## Practical Examples

### Example 1

The ten-oscillator model at 600 K in grains of 300 cm⁻¹ with {math}`\alpha = 200` cm⁻¹: 80 grains, the populations sum to 1, the matrix is symmetric, and the thermal population is stationary under collisions, {math}`C\sqrt f = \sqrt f`.

<!-- example: natsci/reference/rate_theory/master_equation_1.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto m = rt::master_equation(r, 300, 200.0);
  out.writeln("grains =", m.rate.numel(), " sum of population =", m.population.sum().item<double>());
  out.writeln("asymmetry of the coupling =", flat(m.coupling.sub(m.coupling.transpose(0, 1)).abs().amax())[0]);
  out.writeln("largest |C sqrt(f) - sqrt(f)| / sqrt(f) =", flat(m.coupling.matmul(m.population.sqrt().unsqueeze(-1)).squeeze(-1).sub(m.population.sqrt()).div(m.population.sqrt()).abs().amax())[0]);
}
```

Output

```text
grains = 80  sum of population = 1.000e+00
asymmetry of the coupling = 5.551e-17
largest |C sqrt(f) - sqrt(f)| / sqrt(f) = 6.038e-16
```
<!-- /example -->

### Example 2

The grain rate constants: zero below the threshold of 4000 cm⁻¹ and rising with the energy, for every fourth grain from the ninth.

<!-- example: natsci/reference/rate_theory/master_equation_2.cpp -->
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
  const auto m = rt::master_equation(r, 300, 200.0);
  out.writeln("grain energy =", flat(m.grain_energy.slice(0, 8, 40, 4)));
  out.writeln("rate =", flat(m.rate.slice(0, 8, 40, 4)));
}
```

Output

```text
grain energy = [2.5495e+03, 3.7495e+03, 4.9495e+03, 6.1495e+03, 7.3495e+03, 8.5495e+03, 9.7495e+03, 1.0950e+04]
rate = [0.0000e+00, 0.0000e+00, 1.6956e+09, 1.7407e+10, 6.6150e+10, 1.6094e+11, 3.0554e+11, 4.9694e+11]
```
<!-- /example -->

### Example 3

A larger mean energy transfer spreads the collisions over more grains: the average diagonal element of the coupling matrix falls from 0.995 at 50 cm⁻¹ through 0.63 at 200 and 0.07 at 1000 to 0.03 at 2000 cm⁻¹.

<!-- example: natsci/reference/rate_theory/master_equation_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({600.0}));
  const auto eye = pluss::series::eye(80, pluss::Config{}.with_dtype(f64));
  for (const double alpha : {50.0, 200.0, 1000.0, 2000.0}) {
    const auto m = rt::master_equation(r, 300, alpha);
    out.writeln("alpha =", alpha, " mean diagonal =", flat(m.coupling.mul(eye).sum())[0] / 80.0);
  }
}
```

Output

```text
alpha = 50.000  mean diagonal = 0.995
alpha = 200.000  mean diagonal = 0.625
alpha = 1000.000  mean diagonal = 0.074
alpha = 2000.000  mean diagonal = 0.027
```
<!-- /example -->

### Example 4

Several temperatures in one `Rrkm` are refused; the master equation is for one.

<!-- example: natsci/reference/rate_theory/master_equation_4.cpp -->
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
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({500.0, 600.0}));
  try {
    rt::master_equation(r, 300, 200.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: master_equation: one temperature, at least two grains, grain >= 1 cm^-1, alpha > 0
```
<!-- /example -->

## See Also

- [`rt::weak_collision`](weak_collision.md) solves it.
- [`rt::rrkm`](rrkm.md) provides the rates and the population.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hindered_rotor_partition.html">
    <span class="label">Previous</span>
    <span class="title">hindered_rotor_partition</span>
  </a>
  <a class="next-link" href="weak_collision.html">
    <span class="label">Next</span>
    <span class="title">weak_collision</span>
  </a>
</div>
<!-- apiref:nav:end -->
