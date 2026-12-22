# `quantum::purity`

[Back to Quantum states and operators](../states.md)

How mixed a state is.

## Signature

```cpp
pluss::Series quantum::purity(
    const quantum::Op& state);
```

## What It Does

{math}`\mathrm{tr}(\rho^2)`: 1 for a pure state and {math}`1/d` for the maximally mixed state of dimension {math}`d`. It is the cheap check that a density matrix is still pure after an evolution.

## Parameters

`state`
: A density matrix or batch of them.

## Returns

A `Series` of the batch shape.

## Errors

Raises no error for a valid operator.

## Practical Examples

### Example 1

A pure state has purity 1; the equal mixture of two basis states has purity one half.

<!-- example: natsci/reference/states/purity_1.cpp -->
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
  out.writeln("pure =", flat(quantum::purity(quantum::density(plus)).real()), " mixed =", flat(quantum::purity(mixed).real()));
}
```

Output

```text
pure = [1.0000]  mixed = [0.5000]
```
<!-- /example -->

### Example 2

One qubit of a Bell pair is maximally mixed: reduce it and ask.

<!-- example: natsci/reference/states/purity_2.cpp -->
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
  const auto reduced = quantum::partial_trace(quantum::density(bell), {0});
  out.writeln("purity of one qubit of the Bell pair =", flat(quantum::purity(reduced).real()));
}
```

Output

```text
purity of one qubit of the Bell pair = [0.5000]
```
<!-- /example -->

### Example 3

A mixture of {math}`|0\rangle` with weight {math}`w` and {math}`|1\rangle` has purity {math}`w^2 + (1-w)^2`.

<!-- example: natsci/reference/states/purity_3.cpp -->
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
  const auto w = pluss::series::make({1.0, 0.9, 0.7, 0.5});
  const auto wc = w.reshape({4, 1, 1});
  const auto rho = quantum::op(R(wc.mul(pluss::series::make({{1.0, 0.0}, {0.0, 0.0}})).add(wc.neg().add(1.0).mul(pluss::series::make({{0.0, 0.0}, {0.0, 1.0}})))));
  out.writeln("purity =", flat(quantum::purity(rho).real()), " w^2 + (1-w)^2 =", flat(w.square().add(w.neg().add(1.0).square())));
}
```

Output

```text
purity = [1.0000, 0.8200, 0.5800, 0.5000]  w^2 + (1-w)^2 = [1.0000, 0.8200, 0.5800, 0.5000]
```
<!-- /example -->

## See Also

- [`quantum::entropy`](entropy.md) is the finer measure.
- [`quantum::density`](density.md) builds a pure density matrix.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="apply.html">
    <span class="label">Previous</span>
    <span class="title">apply</span>
  </a>
  <a class="next-link" href="spectrum.html">
    <span class="label">Next</span>
    <span class="title">spectrum</span>
  </a>
</div>
<!-- apiref:nav:end -->
