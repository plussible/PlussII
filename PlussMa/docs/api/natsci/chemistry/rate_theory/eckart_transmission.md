# `rt::eckart_transmission`

[Back to Rate theory](../rate_theory.md)

The probability of tunnelling through an Eckart barrier at a given energy.

## Signature

```cpp
pluss::Series rt::eckart_transmission(
    const pluss::Series& energy,
    const pluss::Series& v1,
    const pluss::Series& v2,
    const pluss::Series& imaginary_wavenumber_cm);
```

## What It Does

The probability {math}`T(E)` that a particle with the energy {math}`E` crosses an Eckart barrier, the exact quantum result for a barrier of the shape {math}`V(x) = Ay/(1+y) + By/(1+y)^2`, {math}`y = e^{2\pi x/L}`. The barrier is fixed by the heights {math}`V_1` and {math}`V_2` above the reactant and the product asymptotes and by the curvature at the top, given as an imaginary wavenumber {math}`\nu^\ddagger`. Energies are in J/mol above the reactant asymptote. The probability rises from 0 far below the barrier to 1 far above it, and is one half near the top of a symmetric one; for an endothermic reaction it is exactly 0 below the energy {math}`V_1 - V_2` of the product asymptote. [`rt::eckart`](eckart.md) integrates it over a thermal distribution.

## Parameters

`energy`
: The energies in J/mol above the reactant asymptote, a `Series`.

`v1`
: The height of the barrier above the reactants in J/mol (zero-point energies included), a `Series` that broadcasts with `energy`.

`v2`
: The height of the barrier above the products in J/mol, a `Series` that broadcasts with `energy`; it exceeds `v1` for an exothermic reaction.

`imaginary_wavenumber_cm`
: The magnitude of the imaginary wavenumber at the top, in cm⁻¹, a `Series` that broadcasts with `energy`: the larger it is, the thinner the barrier.

## Returns

The transmission probability between 0 and 1, a `Series` of the broadcast shape.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

A symmetric barrier of 40 kJ/mol with an imaginary wavenumber of 1000 cm⁻¹ (curvature {math}`h\nu` = 11.96 kJ/mol): T is 0.53 at the top, and follows the parabolic form {math}`1/(1+e^{2\pi(V-E)/h\nu})` closely near it.

<!-- example: natsci/reference/rate_theory/eckart_transmission_1.cpp -->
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
  const auto e = pluss::series::make({0.0, 10000.0, 30000.0, 40000.0, 50000.0, 70000.0});
  const auto v = pluss::series::full({6}, 40000.0, f64);
  const auto t = rt::eckart_transmission(e, v, v, pluss::series::full({6}, 1000.0, f64));
  const double hnu = hc * 1000.0 * avogadro;
  out.writeln("T =", flat(t));
  out.writeln("parabolic =", flat(e.sub(40000.0).mul(-2.0 * std::numbers::pi / hnu).exp().add(1.0).reciprocal()));
}
```

Output

```text
T = [0.00000, 0.00000, 0.00402, 0.52937, 0.99380, 1.00000]
parabolic = [0.00000, 0.00000, 0.00521, 0.50000, 0.99479, 1.00000]
```
<!-- /example -->

### Example 2

An exothermic reaction (barrier 40 kJ/mol from the reactants, 140 from the products): the barrier is open at every energy: the probability is 0 at zero energy, 8×10⁻⁶ at 20 kJ/mol, 0.52 at the top and 1 above.

<!-- example: natsci/reference/rate_theory/eckart_transmission_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(5));
  const auto e = pluss::series::make({0.0, 20000.0, 40000.0, 60000.0});
  const auto t = rt::eckart_transmission(e, pluss::series::full({4}, 40000.0, f64), pluss::series::full({4}, 140000.0, f64), pluss::series::full({4}, 1000.0, f64));
  out.writeln("T =", flat(t));
}
```

Output

```text
T = [0.00000e+00, 7.83172e-06, 5.15695e-01, 9.99942e-01]
```
<!-- /example -->

### Example 3

An endothermic reaction (barrier 140 kJ/mol from the reactants, 40 from the products): below 100 kJ/mol the products are not reachable and the probability is exactly 0.

<!-- example: natsci/reference/rate_theory/eckart_transmission_3.cpp -->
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
  const auto e = pluss::series::make({50000.0, 99000.0, 101000.0, 140000.0, 200000.0});
  const auto t = rt::eckart_transmission(e, pluss::series::full({5}, 140000.0, f64), pluss::series::full({5}, 40000.0, f64), pluss::series::full({5}, 1000.0, f64));
  out.writeln("T =", flat(t));
}
```

Output

```text
T = [0.00000, 0.00000, 0.00000, 0.51570, 1.00000]
```
<!-- /example -->

### Example 4

A thinner barrier tunnels more: at 30 kJ/mol below the top of a 40 kJ/mol barrier the probability for imaginary wavenumbers of 500, 1000 and 2000 cm⁻¹ rises by orders of magnitude.

<!-- example: natsci/reference/rate_theory/eckart_transmission_4.cpp -->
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
  const auto nu = pluss::series::make({500.0, 1000.0, 2000.0});
  const auto t = rt::eckart_transmission(pluss::series::full({3}, 10000.0, f64), pluss::series::full({3}, 40000.0, f64), pluss::series::full({3}, 40000.0, f64), nu);
  out.writeln("T at E = 10 kJ/mol =", flat(t));
}
```

Output

```text
T at E = 10 kJ/mol = [5.9846e-19, 8.4497e-10, 3.4708e-05]
```
<!-- /example -->

## See Also

- [`rt::eckart`](eckart.md) is the thermally averaged correction.
- [`rt::wigner`](wigner.md) is the simple approximation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="wigner.html">
    <span class="label">Previous</span>
    <span class="title">wigner</span>
  </a>
  <a class="next-link" href="eckart.html">
    <span class="label">Next</span>
    <span class="title">eckart</span>
  </a>
</div>
<!-- apiref:nav:end -->
