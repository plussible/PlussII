# `rt::hindered_rotor_partition`

[Back to Rate theory](../rate_theory.md)

The partition function of a hindered internal rotor.

## Signature

```cpp
pluss::Series rt::hindered_rotor_partition(
    const pluss::Series& levels,
    const pluss::Series& temperature,
    std::int64_t symmetry = 1);
```

## What It Does

The sum {math}`Q = \sum_n e^{-E_n/k_BT}` over the levels of [`rt::hindered_rotor_levels`](hindered_rotor_levels.md), measured from the bottom of the potential, divided by the symmetry number {math}`N` so as to count one well. It lies between two limits: for a low barrier it tends to the free-rotor sum {math}`\sqrt{\pi k_BT/\varepsilon}` ({math}`\varepsilon = \hbar^2/2I`), and for a high one to that of {math}`N` harmonic oscillators, divided by {math}`N`. The sum is split into a factor for the lowest level and one for the differences, so a high barrier does not underflow.

## Parameters

`levels`
: The levels in J, a rank-1 `Series` from [`rt::hindered_rotor_levels`](hindered_rotor_levels.md).

`temperature`
: The temperatures in K, a `Series` of any shape.

`symmetry`
: The number by which the sum is divided; the symmetry number of the rotor for the usual one-well convention, 1 for the sum itself.

## Returns

The partition function, a `Series` of the shape of `temperature`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

A free rotor (zero barrier) at 300 K: the sum is the classical value {math}`\sqrt{\pi k_BT/\varepsilon}`.

<!-- example: natsci/reference/rate_theory/hindered_rotor_partition_1.cpp -->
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

  // a methyl rotor: moment of inertia 5.3 u A^2, barrier 12 kJ/mol, three equivalent minima
  const double inertia = 5.3 * 1.66053906660e-27 * 1e-20, barrier = 12000.0 / avogadro, hbar = planck / (2.0 * std::numbers::pi);
  const auto levels = rt::hindered_rotor_levels(inertia, 0.0, 3);
  const double eps = hbar * hbar / (2.0 * inertia);
  out.writeln("Q =", flat(rt::hindered_rotor_partition(levels, pluss::series::make({300.0})))[0], " sqrt(pi kT / eps) =", std::sqrt(std::numbers::pi * kb * 300.0 / eps));
}
```

Output

```text
Q = 14.3509  sqrt(pi kT / eps) = 14.3509
```
<!-- /example -->

### Example 2

A high barrier (60 kJ/mol, 3 wells): at 300 K the sum over all levels is three times the sum of one harmonic well, {math}`e^{-\hbar\omega/2k_BT}/(1-e^{-\hbar\omega/k_BT})`, up to anharmonicity.

<!-- example: natsci/reference/rate_theory/hindered_rotor_partition_2.cpp -->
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

  // a methyl rotor: moment of inertia 5.3 u A^2, barrier 12 kJ/mol, three equivalent minima
  const double inertia = 5.3 * 1.66053906660e-27 * 1e-20, barrier = 12000.0 / avogadro, hbar = planck / (2.0 * std::numbers::pi);
  const double high = 60000.0 / avogadro, omega = 3.0 * std::sqrt(high / (2.0 * inertia));
  const auto levels = rt::hindered_rotor_levels(inertia, high, 3);
  const double x = hbar * omega / (kb * 300.0);
  out.writeln("Q =", flat(rt::hindered_rotor_partition(levels, pluss::series::make({300.0})))[0], " 3 harmonic wells =", 3.0 * std::exp(-0.5 * x) / (1.0 - std::exp(-x)));
}
```

Output

```text
Q = 1.4688  3 harmonic wells = 1.4438
```
<!-- /example -->

### Example 3

The methyl rotor between the two limits at several temperatures, with the symmetry number 3 as `symmetry` to count one well: the partition function rises from the harmonic value toward the free-rotor one.

<!-- example: natsci/reference/rate_theory/hindered_rotor_partition_3.cpp -->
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

  // a methyl rotor: moment of inertia 5.3 u A^2, barrier 12 kJ/mol, three equivalent minima
  const double inertia = 5.3 * 1.66053906660e-27 * 1e-20, barrier = 12000.0 / avogadro, hbar = planck / (2.0 * std::numbers::pi);
  const auto levels = rt::hindered_rotor_levels(inertia, barrier, 3);
  const auto t = pluss::series::make({100.0, 200.0, 300.0, 500.0, 1000.0});
  out.writeln("Q per well =", flat(rt::hindered_rotor_partition(levels, t, 3)));
  out.writeln("free rotor / 3 =", flat(t.mul(kb * std::numbers::pi / (hbar * hbar / (2.0 * inertia))).sqrt().div(3.0)));
}
```

Output

```text
Q per well = [0.337, 0.813, 1.295, 2.309, 4.811]
free rotor / 3 = [2.762, 3.906, 4.784, 6.176, 8.734]
```
<!-- /example -->

## See Also

- [`rt::hindered_rotor_levels`](hindered_rotor_levels.md) gives the levels.
- [`rt::vibrational`](vibrational.md) is the harmonic partition function that a stiff rotor approaches.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hindered_rotor_levels.html">
    <span class="label">Previous</span>
    <span class="title">hindered_rotor_levels</span>
  </a>
  <a class="next-link" href="master_equation.html">
    <span class="label">Next</span>
    <span class="title">master_equation</span>
  </a>
</div>
<!-- apiref:nav:end -->
