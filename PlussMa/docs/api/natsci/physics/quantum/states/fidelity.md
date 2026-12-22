# `quantum::fidelity`

[Back to Quantum states and operators](../states.md)

How close two states are, as a squared overlap.

## Signature

```cpp
pluss::Series quantum::fidelity(
    const quantum::Ket& left,
    const quantum::Ket& right);

pluss::Series quantum::fidelity(
    const quantum::Ket& left,
    const quantum::Op& right,
    double tolerance = 1e-9);

pluss::Series quantum::fidelity(
    const quantum::Op& left,
    const quantum::Op& right,
    double tolerance = 1e-9);
```

## What It Does

The fidelity {math}`F = |\langle\psi|\phi\rangle|^2` of two pure states, {math}`\langle\psi|\rho|\psi\rangle` of a pure and a mixed state, and {math}`\left(\mathrm{tr}\sqrt{\sqrt\rho\,\sigma\sqrt\rho}\right)^2` of two mixed states: 1 when the states are the same and 0 when they are orthogonal. It is the square of [`quantum::root_fidelity`](root_fidelity.md).

## Parameters

`left`, `right`
: The two states: each a `quantum::Ket` or a density matrix `quantum::Op`, in the three combinations of the signatures.

`tolerance`
: How far a density matrix may be from Hermitian.

## Returns

A real `Series` of the batch shape.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the sizes differ or a matrix is not Hermitian within the tolerance.

## Practical Examples

### Example 1

Two pure states: {math}`|0\rangle` and {math}`|+\rangle` have the fidelity one half; a state with itself has 1; orthogonal states 0.

<!-- example: natsci/reference/states/fidelity_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln("|0>,|+> =", flat(quantum::fidelity(zero, plus)), " |0>,|0> =", flat(quantum::fidelity(zero, zero)), " |0>,|1> =", flat(quantum::fidelity(zero, one)));
}
```

Output

```text
|0>,|+> = [0.5000]  |0>,|0> = [1.0000]  |0>,|1> = [0.0000]
```
<!-- /example -->

### Example 2

A pure and a mixed state: {math}`|0\rangle` against the maximally mixed qubit is one half.

<!-- example: natsci/reference/states/fidelity_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mixed = quantum::op(eye2.value().mul(0.5));
  out.writeln("F =", flat(quantum::fidelity(zero, mixed)));
}
```

Output

```text
F = [0.5000]
```
<!-- /example -->

### Example 3

Two mixed states: the fidelity of a state with itself is 1, and between {math}`\mathrm{diag}(1, 0)` and the maximally mixed state it is one half.

<!-- example: natsci/reference/states/fidelity_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mixed = quantum::op(eye2.value().mul(0.5));
  const auto p0 = quantum::density(zero);
  out.writeln("same =", flat(quantum::fidelity(mixed, mixed)), " projector against mixed =", flat(quantum::fidelity(p0, mixed)));
}
```

Output

```text
same = [1.0000]  projector against mixed = [0.5000]
```
<!-- /example -->

## See Also

- [`quantum::root_fidelity`](root_fidelity.md) is its square root.
- [`quantum::inner`](inner.md) is the overlap amplitude.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="entropy.html">
    <span class="label">Previous</span>
    <span class="title">entropy</span>
  </a>
  <a class="next-link" href="root_fidelity.html">
    <span class="label">Next</span>
    <span class="title">root_fidelity</span>
  </a>
</div>
<!-- apiref:nav:end -->
