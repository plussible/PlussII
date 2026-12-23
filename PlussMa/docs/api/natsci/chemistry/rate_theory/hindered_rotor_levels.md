# `rt::hindered_rotor_levels`

[Back to Rate theory](../rate_theory.md)

The energy levels of a hindered internal rotor.

## Signature

```cpp
pluss::Series rt::hindered_rotor_levels(
    double moment_of_inertia,
    double barrier,
    std::int64_t symmetry,
    std::int64_t cutoff = 60);
```

## What It Does

The energies of a group that turns about a bond against a periodic barrier, {math}`H = -(\hbar^2/2I)\,d^2/d\varphi^2 + (V_0/2)(1 - \cos N\varphi)`, with the moment of inertia {math}`I`, the barrier height {math}`V_0` and {math}`N` equivalent minima, such as the methyl group of ethane. The Hamiltonian is written in plane waves {math}`e^{im\varphi}` for {math}`|m|` up to `cutoff` and diagonalised exactly. For a zero barrier the levels are those of a free rotor, {math}`\hbar^2m^2/2I`; for a high barrier they are those of {math}`N` identical harmonic wells with {math}`\omega = N\sqrt{V_0/2I}`, in groups of {math}`N` nearly equal levels, split by tunnelling. Energies are measured from the bottom of the potential. The partition function follows from [`rt::hindered_rotor_partition`](hindered_rotor_partition.md).

## Parameters

`moment_of_inertia`
: The reduced moment of inertia of the rotor in kg m², positive.

`barrier`
: The barrier height {math}`V_0` in J per molecule, not negative.

`symmetry`
: The number {math}`N` of equivalent minima (3 for a methyl group), at least 1.

`cutoff`
: The largest plane-wave index; it must exceed `symmetry`. 60 resolves the lowest 20 or so levels of a barrier of some kJ/mol; raise it for levels of high energy or a stiff rotor.

## Returns

The `2*cutoff + 1` levels in J, sorted from the lowest, as a `Series`.

## Errors

Raises `pluss::Error` when the moment of inertia is not positive, the barrier is negative, `symmetry` is below 1 or `cutoff` is not above `symmetry`.

## Practical Examples

### Example 1

The methyl rotor of ethane: the lowest nine levels in cm⁻¹ come in groups of three (the ground state, and then the first and second excited torsional states); the spacing between the groups is close to the harmonic {math}`N\sqrt{V_0/2I}/2\pi c` = 169 cm⁻¹, reduced by anharmonicity.

<!-- example: natsci/reference/rate_theory/hindered_rotor_levels_1.cpp -->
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
  out.writeln("levels (cm^-1) =", flat(levels.slice(0, 0, 9, 1).div(hc)));
  out.writeln("harmonic spacing (cm^-1) =", hbar * 3.0 * std::sqrt(barrier / (2.0 * inertia)) / hc);
}
```

Output

```text
levels (cm^-1) = [82.899, 82.899, 82.899, 244.857, 244.857, 244.857, 398.806, 398.806, 398.806]
harmonic spacing (cm^-1) = 169.457
```
<!-- /example -->

### Example 2

A zero barrier: the free rotor has the levels {math}`\hbar^2m^2/2I` with {math}`m = 0, \pm1, \pm2, \dots`, a single level at 0 and pairs of equal levels above it, at 0, 1, 1, 4, 4, 9, 9 times the first one.

<!-- example: natsci/reference/rate_theory/hindered_rotor_levels_2.cpp -->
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
  const double first = hbar * hbar / (2.0 * inertia);
  out.writeln("levels / (hbar^2 / 2I) =", flat(levels.slice(0, 0, 7, 1).div(first)));
}
```

Output

```text
levels / (hbar^2 / 2I) = [0.0000, 1.0000, 1.0000, 4.0000, 4.0000, 9.0000, 9.0000]
```
<!-- /example -->

### Example 3

The cutoff: 30, 60 and 120 plane waves give the same low levels.

<!-- example: natsci/reference/rate_theory/hindered_rotor_levels_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));

  // a methyl rotor: moment of inertia 5.3 u A^2, barrier 12 kJ/mol, three equivalent minima
  const double inertia = 5.3 * 1.66053906660e-27 * 1e-20, barrier = 12000.0 / avogadro, hbar = planck / (2.0 * std::numbers::pi);
  for (const int cutoff : {30, 60, 120})
    out.writeln("cutoff", cutoff, " lowest three (cm^-1) =", flat(rt::hindered_rotor_levels(inertia, barrier, 3, cutoff).slice(0, 0, 3, 1).div(hc)));
}
```

Output

```text
cutoff 30  lowest three (cm^-1) = [82.898715, 82.898716, 82.898716]
cutoff 60  lowest three (cm^-1) = [82.898715, 82.898716, 82.898716]
cutoff 120  lowest three (cm^-1) = [82.898715, 82.898716, 82.898716]
```
<!-- /example -->

### Example 4

A rotor with two minima ({math}`N = 2`) and a barrier of 20 kJ/mol: the ground pair is split by tunnelling and the harmonic spacing is {math}`\hbar N\sqrt{V_0/2I}` = 146 cm⁻¹, reduced to 143 by anharmonicity.

<!-- example: natsci/reference/rate_theory/hindered_rotor_levels_4.cpp -->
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
  const double high = 20000.0 / avogadro;
  const auto levels = rt::hindered_rotor_levels(inertia, high, 2);
  out.writeln("lowest four (cm^-1) =", flat(levels.slice(0, 0, 4, 1).div(hc)), " harmonic spacing =", hbar * 2.0 * std::sqrt(high / (2.0 * inertia)) / hc);
}
```

Output

```text
lowest four (cm^-1) = [72.118, 72.118, 214.709, 214.709]  harmonic spacing = 145.845
```
<!-- /example -->

### Example 5

A moment of inertia that is not positive, or a cutoff that does not exceed the symmetry number, is refused.

<!-- example: natsci/reference/rate_theory/hindered_rotor_levels_5.cpp -->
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
    rt::hindered_rotor_levels(0.0, 1e-20, 3);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    rt::hindered_rotor_levels(1e-46, 1e-20, 3, 3);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: hindered_rotor_levels: I > 0, V0 >= 0, N >= 1 and a plane-wave cutoff above N
natsci: hindered_rotor_levels: I > 0, V0 >= 0, N >= 1 and a plane-wave cutoff above N
```
<!-- /example -->

## See Also

- [`rt::hindered_rotor_partition`](hindered_rotor_partition.md) sums the levels.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="strong_collision.html">
    <span class="label">Previous</span>
    <span class="title">strong_collision</span>
  </a>
  <a class="next-link" href="hindered_rotor_partition.html">
    <span class="label">Next</span>
    <span class="title">hindered_rotor_partition</span>
  </a>
</div>
<!-- apiref:nav:end -->
