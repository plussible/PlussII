# `rt::beyer_swinehart`

[Back to Rate theory](../rate_theory.md)

The exact density of vibrational states of a set of harmonic oscillators.

## Signature

```cpp
pluss::Series rt::beyer_swinehart(
    const std::vector<std::int64_t>& wavenumbers,
    std::int64_t bins,
    const pluss::Config& cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
```

## What It Does

The number of vibrational states of a molecule in each interval of 1 cm⁻¹ of energy, counted exactly by the algorithm of Beyer and Swinehart: each oscillator of wavenumber {math}`\nu` turns the density {math}`\rho(E)` into {math}`\sum_{k\ge0}\rho(E - k\nu)`. The energies are the integers {math}`E = 0, 1, \dots, \text{bins}-1` in cm⁻¹ above the zero-point level, so the wavenumbers must be whole numbers. Because each step is a cumulative sum along a stride, the work is a few array operations per oscillator, with no loop over energies. The result feeds [`rt::rrkm`](rrkm.md).

## Parameters

`wavenumbers`
: The wavenumbers of the oscillators in cm⁻¹, each a whole number of at least 1; the vector may hold equal values.

`bins`
: The number of energy bins, at least 2; the energies run from 0 to `bins - 1` cm⁻¹.

`cfg`
: The data type and device of the result; the default is `Float64` on the host. Counts are exact up to the precision of the type.

## Returns

A `Series` of length `bins` that holds the number of states at each energy.

## Errors

Raises `pluss::Error` when `bins` is below 2 or a wavenumber is below 1.

## Practical Examples

### Example 1

One oscillator of 100 cm⁻¹ has one state at each multiple of 100 and none between: 10 non-empty bins in 1000.

<!-- example: natsci/reference/rate_theory/beyer_swinehart_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto rho = rt::beyer_swinehart({100}, 1000);
  out.writeln("rho at 0, 100, 150, 900 =", flat(rho.select(0, 0))[0], flat(rho.select(0, 100))[0], flat(rho.select(0, 150))[0], flat(rho.select(0, 900))[0]);
  out.writeln("non-empty bins =", flat(rho.gt(0.0).to(f64).sum())[0]);
}
```

Output

```text
rho at 0, 100, 150, 900 = 1.0 1.0 0.0 1.0
non-empty bins = 10.0
```
<!-- /example -->

### Example 2

Two oscillators of 100 and 150 cm⁻¹ against a direct count of the pairs {math}`(n_1, n_2)` with {math}`100n_1 + 150n_2 = E`: every bin agrees.

<!-- example: natsci/reference/rate_theory/beyer_swinehart_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto rho = rt::beyer_swinehart({100, 150}, 1000);
  const auto counts = flat(rho);
  double worst = 0.0;
  for (int e = 0; e < 1000; ++e) {
    int pairs = 0;
    for (int n1 = 0; 100 * n1 <= e; ++n1)
      for (int n2 = 0; 100 * n1 + 150 * n2 <= e; ++n2) pairs += (100 * n1 + 150 * n2 == e);
    worst = std::max(worst, std::abs(counts[static_cast<std::size_t>(e)] - pairs));
  }
  out.writeln("largest difference over 1000 bins =", worst);
}
```

Output

```text
largest difference over 1000 bins = 0.0
```
<!-- /example -->

### Example 3

Five oscillators (400, 700, 1100, 1500 and 1900 cm⁻¹): the counts are exact but sparse, as the states sit at whole-number energies, so the mean over a window of 400 cm⁻¹ is compared with the classical estimate {math}`(E + \tfrac12\sum\nu)^{s-1}/((s-1)!\prod\nu)` with {math}`s = 5`: they agree to 8% at 6000 cm⁻¹ and 3% at 12000 cm⁻¹.

<!-- example: natsci/reference/rate_theory/beyer_swinehart_3.cpp -->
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
  const auto rho = rt::beyer_swinehart({400, 700, 1100, 1500, 1900}, 12201);
  const double product = 400.0 * 700.0 * 1100.0 * 1500.0 * 1900.0, half = 0.5 * (400.0 + 700.0 + 1100.0 + 1500.0 + 1900.0);
  for (const int e : {6000, 9000, 12000})
    out.writeln("E =", e, " mean rho over 400 cm^-1 =", flat(rho.slice(0, e - 200, e + 200, 1).mean())[0], " classical =", std::pow(e + half, 4.0) / (24.0 * product));
}
```

Output

```text
E = 6000  mean rho over 400 cm^-1 = 2.6250e-01  classical = 2.8466e-01
E = 9000  mean rho over 400 cm^-1 = 8.7750e-01  classical = 9.2028e-01
E = 12000  mean rho over 400 cm^-1 = 2.2075e+00  classical = 2.2774e+00
```
<!-- /example -->

### Example 4

A single precision result, with `cfg`: the counts are small whole numbers and are the same.

<!-- example: natsci/reference/rate_theory/beyer_swinehart_4.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto a = rt::beyer_swinehart({300, 500, 700}, 2000);
  const auto b = rt::beyer_swinehart({300, 500, 700}, 2000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  out.writeln("dtype =", b.scalar_type() == pluss::ScalarType::Float32 ? "Float32" : "other", " largest difference =", flat(a.sub(b.to(f64)).abs().amax())[0]);
}
```

Output

```text
dtype = Float32  largest difference = 0.0
```
<!-- /example -->

### Example 5

A wavenumber below 1 and a grid of one bin are refused.

<!-- example: natsci/reference/rate_theory/beyer_swinehart_5.cpp -->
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
    rt::beyer_swinehart({500, 0}, 100);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    rt::beyer_swinehart({500}, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: beyer_swinehart: wavenumbers must be positive integers (cm^-1)
natsci: beyer_swinehart: need at least two bins
```
<!-- /example -->

## See Also

- [`rt::rrkm`](rrkm.md) turns two densities of states into rate constants.
- [`rt::vibrational`](vibrational.md) is the thermal sum over the same states.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="collision_rate.html">
    <span class="label">Previous</span>
    <span class="title">collision_rate</span>
  </a>
  <a class="next-link" href="rrkm.html">
    <span class="label">Next</span>
    <span class="title">rrkm</span>
  </a>
</div>
<!-- apiref:nav:end -->
