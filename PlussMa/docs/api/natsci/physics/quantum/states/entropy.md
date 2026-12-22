# `quantum::entropy`

[Back to Quantum states and operators](../states.md)

The von Neumann entropy of a state.

## Signature

```cpp
pluss::Series quantum::entropy(
    const quantum::Op& state,
    double base = 2.0,
    double tolerance = 1e-9);
```

## What It Does

{math}`S = -\mathrm{tr}(\rho \log \rho)`: 0 for a pure state and {math}`\log d` for the maximally mixed state of dimension {math}`d`. Applied to the reduced state of a subsystem it measures the entanglement with the rest.

## Parameters

`state`
: A density matrix or batch of them.

`base`
: The base of the logarithm: 2 gives bits, `e` gives nats.

`tolerance`
: How far from Hermitian the matrix may be.

## Returns

A real `Series` of the batch shape.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the matrix is not Hermitian within the tolerance.

## Practical Examples

### Example 1

A pure state has no entropy; the maximally mixed qubit has one bit.

<!-- example: natsci/reference/states/entropy_1.cpp -->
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
  out.writeln("pure =", flat(quantum::entropy(quantum::density(plus)).abs()), " mixed =", flat(quantum::entropy(mixed)));
}
```

Output

```text
pure = [0.000000]  mixed = [1.000000]
```
<!-- /example -->

### Example 2

One qubit of the Bell pair carries one bit of entanglement entropy.

<!-- example: natsci/reference/states/entropy_2.cpp -->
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
  out.writeln("entropy of one qubit =", flat(quantum::entropy(quantum::partial_trace(quantum::density(bell), {0}))), " bits");
}
```

Output

```text
entropy of one qubit = [1.000000]  bits
```
<!-- /example -->

### Example 3

In nats the maximally mixed qubit has {math}`\ln 2 \approx 0.6931`.

<!-- example: natsci/reference/states/entropy_3.cpp -->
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
  out.writeln("entropy =", flat(quantum::entropy(mixed, std::numbers::e)), " ln 2 =", std::log(2.0));
}
```

Output

```text
entropy = [0.693147]  ln 2 = 0.693147
```
<!-- /example -->

## See Also

- [`quantum::purity`](purity.md) is the cheaper measure.
- [`quantum::partial_trace`](partial_trace.md) gives the reduced state of a subsystem.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ground.html">
    <span class="label">Previous</span>
    <span class="title">ground</span>
  </a>
  <a class="next-link" href="fidelity.html">
    <span class="label">Next</span>
    <span class="title">fidelity</span>
  </a>
</div>
<!-- apiref:nav:end -->
