# `rt::eyring_fit`

[Back to Rate theory](../rate_theory.md)

The enthalpy and entropy of activation from measured rate constants.

## Signature

```cpp
rt::EyringFit rt::eyring_fit(
    const pluss::Series& temperature,
    const pluss::Series& rate_constant);
```

## What It Does

The Eyring analysis of rate constants measured at several temperatures: a least-squares line of {math}`\ln(k/T)` against {math}`1/T`, {math}`\ln(k/T) = \ln(k_B/h) + \Delta S^\ddagger/R - \Delta H^\ddagger/RT`, whose slope gives the enthalpy of activation and whose intercept gives the entropy of activation, with the standard errors of both. The entropy refers to the standard concentration implied by the unit of the rate constants (for a bimolecular constant in L mol⁻¹ s⁻¹ it is for 1 mol/L).

`rt::EyringFit` with fields:

| Field | Type | Meaning |
|---|---|---|
| `enthalpy` | `pluss::Series` | The enthalpy of activation {math}`\Delta H^\ddagger` in J/mol (a rank-0 `Series`). |
| `entropy` | `pluss::Series` | The entropy of activation {math}`\Delta S^\ddagger` in J/(mol K). |
| `enthalpy_error` | `pluss::Series` | The standard error of the enthalpy. |
| `entropy_error` | `pluss::Series` | The standard error of the entropy. |

## Parameters

`temperature`
: The temperatures of the measurements in K, a rank-1 `Series` with at least three points.

`rate_constant`
: The rate constants measured at those temperatures, a `Series` of the same length, positive.

## Returns

A `rt::EyringFit`; read each field with `item<double>()`.

## Errors

Raises `pluss::Error` (message beginning `natsci: eyring_fit`) when the inputs are not rank-1 of the same length, when there are fewer than three points, or when a temperature or a rate constant is not positive.

## Practical Examples

### Example 1

Rate constants computed with {math}`\Delta H^\ddagger = 60` kJ/mol and {math}`\Delta S^\ddagger = -30` J/(mol K) are fitted: both come back, with errors at rounding.

<!-- example: natsci/reference/rate_theory/eyring_fit_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = pluss::series::make({280.0, 290.0, 300.0, 310.0, 320.0, 330.0, 340.0});
  const auto dg = t.mul(30.0).add(60000.0);
  const auto fit = rt::eyring_fit(t, rt::eyring_rate(dg, t));
  out.writeln("dH =", fit.enthalpy.item<double>(), " dS =", fit.entropy.item<double>());
  out.writeln("errors =", fit.enthalpy_error.item<double>(), fit.entropy_error.item<double>());
}
```

Output

```text
dH = 60000.0000  dS = -30.0000
errors = 0.0000 0.0000
```
<!-- /example -->

### Example 2

Rate constants with deterministic scatter of up to 4%: the fit returns values within about one standard error of the true 60 kJ/mol and -30 J/(mol K).

<!-- example: natsci/reference/rate_theory/eyring_fit_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto t = pluss::series::make({280.0, 290.0, 300.0, 310.0, 320.0, 330.0, 340.0});
  const auto k = rt::eyring_rate(t.mul(30.0).add(60000.0), t).mul(pluss::series::make({1.03, 0.97, 1.02, 0.96, 1.04, 0.98, 1.01}));
  const auto fit = rt::eyring_fit(t, k);
  out.writeln("dH =", fit.enthalpy.item<double>(), "+-", fit.enthalpy_error.item<double>(), " dS =", fit.entropy.item<double>(), "+-", fit.entropy_error.item<double>());
}
```

Output

```text
dH = 59928.94 +- 513.06  dS = -30.22 +- 1.67
```
<!-- /example -->

### Example 3

The unit of the rate constant sets the standard state of the entropy: a bimolecular constant in m³ mol⁻¹ s⁻¹ gives an entropy lower by {math}`R\ln1000` = 57.4 J/(mol K) than the same constant in L mol⁻¹ s⁻¹.

<!-- example: natsci/reference/rate_theory/eyring_fit_3.cpp -->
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
  const auto t = pluss::series::make({280.0, 300.0, 320.0, 340.0});
  const auto k_si = rt::eyring_rate(t.mul(30.0).add(60000.0), t, 1.0, 2.0);
  const auto fit_si = rt::eyring_fit(t, k_si), fit_l = rt::eyring_fit(t, k_si.mul(1000.0));
  out.writeln("dS (m^3/mol/s) =", fit_si.entropy.item<double>(), " dS (L/mol/s) =", fit_l.entropy.item<double>(), " difference =", fit_l.entropy.item<double>() - fit_si.entropy.item<double>(), " R ln 1000 =", gas * std::log(1000.0));
}
```

Output

```text
dS (m^3/mol/s) = -87.434  dS (L/mol/s) = -30.000  difference = 57.434  R ln 1000 = 57.434
```
<!-- /example -->

### Example 4

A rate constant that is not positive, and a series with too few points, are refused.

<!-- example: natsci/reference/rate_theory/eyring_fit_4.cpp -->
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
  try {
    rt::eyring_fit(pluss::series::make({280.0, 300.0, 320.0}), pluss::series::make({1.0, 0.0, 3.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    rt::eyring_fit(pluss::series::make({280.0, 300.0}), pluss::series::make({1.0, 2.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: eyring_fit: every temperature and rate constant must be positive
natsci: eyring_fit: give a rank-1 temperature and rate constant of the same length, at least 3 points
```
<!-- /example -->

## See Also

- [`rt::eyring_rate`](eyring_rate.md) is the model that is fitted.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eckart.html">
    <span class="label">Previous</span>
    <span class="title">eckart</span>
  </a>
  <a class="next-link" href="collision_rate.html">
    <span class="label">Next</span>
    <span class="title">collision_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
