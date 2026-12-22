# `quantum::spectrum`

[Back to Quantum states and operators](../states.md)

The eigenvalues and eigenvectors of a Hermitian operator.

## Signature

```cpp
quantum::Spectrum quantum::spectrum(
    const quantum::Op& value,
    double tolerance = 1e-9);
```

## What It Does

Diagonalizes a Hermitian operator: the energy levels of a Hamiltonian and the states that have them. The eigenvalues are sorted from the lowest.

`quantum::Spectrum` with fields:

| Field | Type | Meaning |
|---|---|---|
| `values` | `Series` | The real eigenvalues in ascending order, shape `[..., dim]`. |
| `vectors` | `quantum::Op` | The eigenvectors as the columns of a unitary matrix. |

## Parameters

`value`
: A Hermitian operator or batch of them.

`tolerance`
: How far from Hermitian the operator may be; a larger departure is an error.

## Returns

A `quantum::Spectrum`.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the operator is not Hermitian within the tolerance.

## Practical Examples

### Example 1

The levels of {math}`H = \tfrac{\omega}{2}\sigma_z` with {math}`\omega = 4` are {math}`\mp 2`.

<!-- example: natsci/reference/states/spectrum_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sy = quantum::op(C(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}}), pluss::series::make({{0.0, -1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto eye2 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));        // (|0> + |1>) / sqrt 2
  const auto bell = quantum::ket(R(pluss::series::make({s, 0.0, 0.0, s})), {2, 2});  // (|00> + |11>) / sqrt 2
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto h = quantum::op(sz.value().mul(2.0));
  out.writeln("levels =", flat(quantum::spectrum(h).values));
}
```

Output

```text
levels = [-2.000000, 2.000000]
```
<!-- /example -->

### Example 2

A two-level atom with a coupling: {math}`H = \tfrac{\delta}{2}\sigma_z + \tfrac{\omega}{2}\sigma_x` has the levels {math}`\pm\tfrac12\sqrt{\delta^2 + \omega^2}`.

<!-- example: natsci/reference/states/spectrum_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sy = quantum::op(C(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}}), pluss::series::make({{0.0, -1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto eye2 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));        // (|0> + |1>) / sqrt 2
  const auto bell = quantum::ket(R(pluss::series::make({s, 0.0, 0.0, s})), {2, 2});  // (|00> + |11>) / sqrt 2
  out.print_defaults(PrintOptions{}.fixed(8));
  const double delta = 1.0, omega = 2.0;
  const auto h = quantum::op(sz.value().mul(delta / 2.0).add(sx.value().mul(omega / 2.0)));
  out.writeln("levels =", flat(quantum::spectrum(h).values), " exact =", 0.5 * std::sqrt(delta * delta + omega * omega));
}
```

Output

```text
levels = [-1.11803399, 1.11803399]  exact = 1.11803399
```
<!-- /example -->

### Example 3

The eigenvectors diagonalize the operator: {math}`V^\dagger H V` is the diagonal matrix of the levels.

<!-- example: natsci/reference/states/spectrum_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sy = quantum::op(C(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}}), pluss::series::make({{0.0, -1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto eye2 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));        // (|0> + |1>) / sqrt 2
  const auto bell = quantum::ket(R(pluss::series::make({s, 0.0, 0.0, s})), {2, 2});  // (|00> + |11>) / sqrt 2
  out.print_defaults(PrintOptions{}.fixed(6));
  const double delta = 1.0, omega = 2.0;
  const auto h = quantum::op(sz.value().mul(delta / 2.0).add(sx.value().mul(omega / 2.0)));
  const auto sp = quantum::spectrum(h);
  const auto diag = quantum::dag(sp.vectors).value().matmul(h.value()).matmul(sp.vectors.value());
  out.writeln("V^dag H V real parts =", flat(diag.real()));
  out.writeln("largest imaginary part =", flat(diag.imag().abs().amax())[0]);
}
```

Output

```text
V^dag H V real parts = [-1.118034, 0.000000, 0.000000, 1.118034]
largest imaginary part = 0.000000
```
<!-- /example -->

### Example 4

An operator that is not Hermitian has no real spectrum.

<!-- example: natsci/reference/states/spectrum_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sy = quantum::op(C(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}}), pluss::series::make({{0.0, -1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto eye2 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));        // (|0> + |1>) / sqrt 2
  const auto bell = quantum::ket(R(pluss::series::make({s, 0.0, 0.0, s})), {2, 2});  // (|00> + |11>) / sqrt 2
  try {
    quantum::spectrum(quantum::op(R(pluss::series::make({{0.0, 1.0}, {0.0, 0.0}}))));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::spectrum: expected a Hermitian operator
```
<!-- /example -->

## See Also

- [`quantum::ground`](ground.md) is the eigenvector of the lowest value.
- [`quantum::is_herm`](is_herm.md) checks the operator first.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="purity.html">
    <span class="label">Previous</span>
    <span class="title">purity</span>
  </a>
  <a class="next-link" href="ground.html">
    <span class="label">Next</span>
    <span class="title">ground</span>
  </a>
</div>
<!-- apiref:nav:end -->
