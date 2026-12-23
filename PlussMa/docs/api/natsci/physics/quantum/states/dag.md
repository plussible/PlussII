# `quantum::dag`

[Back to Quantum states and operators](../states.md)

The conjugate transpose of an operator.

## Signature

```cpp
quantum::Op quantum::dag(
    const quantum::Op& value);
```

## What It Does

The adjoint {math}`A^\dagger`: the transpose with every entry conjugated. A Hermitian operator equals its adjoint; a unitary one has its adjoint as its inverse.

## Parameters

`value`
: The operator or batch of operators.

## Returns

A `quantum::Op`.

## Errors

Raises no error for a valid operator.

## Practical Examples

### Example 1

{math}`\sigma_y` is Hermitian: its adjoint is itself.

<!-- example: natsci/reference/states/dag_1.cpp -->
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
  const auto d = quantum::dag(sy);
  out.writeln("imaginary parts of sigma_y =", flat(sy.value().imag()), " of its adjoint =", flat(d.value().imag()));
}
```

Output

```text
imaginary parts of sigma_y = [0.0000, -1.0000, 1.0000, 0.0000]  of its adjoint = [-0.0000, -1.0000, 1.0000, -0.0000]
```
<!-- /example -->

### Example 2

A matrix with a single complex entry {math}`i` at (0, 1): its adjoint has {math}`-i` at (1, 0).

<!-- example: natsci/reference/states/dag_2.cpp -->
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
  const auto a = quantum::op(C(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}}), pluss::series::make({{0.0, 1.0}, {0.0, 0.0}})));
  out.writeln("imaginary parts of A =", flat(a.value().imag()), " of the adjoint =", flat(quantum::dag(a).value().imag()));
}
```

Output

```text
imaginary parts of A = [0.0000, 1.0000, 0.0000, 0.0000]  of the adjoint = [-0.0000, -0.0000, -1.0000, -0.0000]
```
<!-- /example -->

### Example 3

The adjoint of a product is the reversed product of the adjoints: {math}`(AB)^\dagger = B^\dagger A^\dagger`, shown by the largest difference.

<!-- example: natsci/reference/states/dag_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto a = quantum::op(C(pluss::series::make({{1.0, 2.0}, {0.0, 1.0}}), pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto b = quantum::op(C(pluss::series::make({{0.0, 1.0}, {3.0, 0.0}}), pluss::series::make({{1.0, 0.0}, {0.0, 2.0}})));
  const auto ab = quantum::op(a.value().matmul(b.value()));
  const auto lhs = quantum::dag(ab).value();
  const auto rhs = quantum::dag(b).value().matmul(quantum::dag(a).value());
  out.writeln("largest difference =", flat(lhs.sub(rhs).abs().amax())[0]);
}
```

Output

```text
largest difference = 0.000e+00
```
<!-- /example -->

## See Also

- [`quantum::is_herm`](is_herm.md) tests for {math}`A = A^\dagger`.
- [`quantum::unitary`](../evolution/unitary.md) builds an operator whose adjoint is its inverse.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prob.html">
    <span class="label">Previous</span>
    <span class="title">prob</span>
  </a>
  <a class="next-link" href="trace.html">
    <span class="label">Next</span>
    <span class="title">trace</span>
  </a>
</div>
<!-- apiref:nav:end -->
