# `quantum::root_fidelity`

[Back to Quantum states and operators](../states.md)

How close two states are, as an overlap amplitude.

## Signature

```cpp
pluss::Series quantum::root_fidelity(
    const quantum::Ket& left,
    const quantum::Ket& right);

pluss::Series quantum::root_fidelity(
    const quantum::Ket& left,
    const quantum::Op& right,
    double tolerance = 1e-9);

pluss::Series quantum::root_fidelity(
    const quantum::Op& left,
    const quantum::Op& right,
    double tolerance = 1e-9);
```

## What It Does

The square root of [`quantum::fidelity`](fidelity.md): {math}`|\langle\psi|\phi\rangle|` for two pure states and {math}`\mathrm{tr}\sqrt{\sqrt\rho\,\sigma\sqrt\rho}` for two mixed ones. Some texts define the fidelity this way.

## Parameters

`left`, `right`
: The two states, in the three combinations of the signatures.

`tolerance`
: How far a density matrix may be from Hermitian.

## Returns

A real `Series` of the batch shape.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the sizes differ or a matrix is not Hermitian within the tolerance.

## Practical Examples

### Example 1

{math}`|0\rangle` and {math}`|+\rangle`: {math}`1/\sqrt 2 \approx 0.7071`.

<!-- example: natsci/reference/states/root_fidelity_1.cpp -->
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
  out.writeln("root fidelity =", flat(quantum::root_fidelity(zero, plus)), " 1/sqrt2 =", s);
}
```

Output

```text
root fidelity = [0.707107]  1/sqrt2 = 0.707107
```
<!-- /example -->

### Example 2

A pure state against a mixed one.

<!-- example: natsci/reference/states/root_fidelity_2.cpp -->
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
  const auto mixed = quantum::op(eye2.value().mul(0.5));
  out.writeln("root fidelity =", flat(quantum::root_fidelity(zero, mixed)), " sqrt(1/2) =", s);
}
```

Output

```text
root fidelity = [0.707107]  sqrt(1/2) = 0.707107
```
<!-- /example -->

### Example 3

It is the square root of the fidelity for two mixed states.

<!-- example: natsci/reference/states/root_fidelity_3.cpp -->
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
  const auto rho = quantum::op(eye2.value().mul(0.5));
  const auto sigma = quantum::density(plus);
  out.writeln("root fidelity squared =", flat(quantum::root_fidelity(rho, sigma).square()), " fidelity =", flat(quantum::fidelity(rho, sigma)));
}
```

Output

```text
root fidelity squared = [0.500000]  fidelity = [0.500000]
```
<!-- /example -->

## See Also

- [`quantum::fidelity`](fidelity.md) is its square.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fidelity.html">
    <span class="label">Previous</span>
    <span class="title">fidelity</span>
  </a>
  <a class="next-link" href="tensor.html">
    <span class="label">Next</span>
    <span class="title">tensor</span>
  </a>
</div>
<!-- apiref:nav:end -->
