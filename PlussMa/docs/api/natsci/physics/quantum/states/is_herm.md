# `quantum::is_herm`

[Back to Quantum states and operators](../states.md)

Whether an operator equals its conjugate transpose.

## Signature

```cpp
pluss::Series quantum::is_herm(
    const quantum::Op& value,
    double rtol = 1e-7,
    double atol = 1e-9);
```

## What It Does

Tests {math}`A = A^\dagger` entry by entry within the tolerances. A Hamiltonian or an observable must be Hermitian; use this to check a matrix you built.

## Parameters

`value`
: The operator or batch of operators.

`rtol`
: The relative tolerance of the comparison.

`atol`
: The absolute tolerance of the comparison.

## Returns

A boolean `Series` of the batch shape, true where the operator is Hermitian.

## Errors

Raises no error for a valid operator.

## Practical Examples

### Example 1

The three Pauli matrices are Hermitian; the matrix with a single entry 1 above the diagonal is not.

<!-- example: natsci/reference/states/is_herm_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto raising = quantum::op(R(pluss::series::make({{0.0, 1.0}, {0.0, 0.0}})));
  out.writeln("sx", flat(quantum::is_herm(sx).to(pluss::ScalarType::Float64)), " sy", flat(quantum::is_herm(sy).to(pluss::ScalarType::Float64)), " sz", flat(quantum::is_herm(sz).to(pluss::ScalarType::Float64)), " raising", flat(quantum::is_herm(raising).to(pluss::ScalarType::Float64)));
}
```

Output

```text
sx [1]  sy [1]  sz [1]  raising [0]
```
<!-- /example -->

### Example 2

A small asymmetry passes a loose tolerance and fails a tight one.

<!-- example: natsci/reference/states/is_herm_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto almost = quantum::op(R(pluss::series::make({{1.0, 0.001}, {0.0, 1.0}})));
  out.writeln("default tolerances", flat(quantum::is_herm(almost).to(pluss::ScalarType::Float64)), " atol 0.01", flat(quantum::is_herm(almost, 1e-7, 1e-2).to(pluss::ScalarType::Float64)));
}
```

Output

```text
default tolerances [0]  atol 0.01 [1]
```
<!-- /example -->

### Example 3

A batch: a Hermitian matrix and a non-Hermitian one give a mask.

<!-- example: natsci/reference/states/is_herm_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto batch = quantum::op(R(pluss::series::make({{{1.0, 2.0}, {2.0, 1.0}}, {{1.0, 2.0}, {3.0, 1.0}}})));
  out.writeln("mask =", flat(quantum::is_herm(batch).to(pluss::ScalarType::Float64)));
}
```

Output

```text
mask = [1, 0]
```
<!-- /example -->

## See Also

- [`quantum::dag`](dag.md) is the adjoint that is compared.
- [`quantum::spectrum`](spectrum.md) needs a Hermitian operator.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="trace.html">
    <span class="label">Previous</span>
    <span class="title">trace</span>
  </a>
  <a class="next-link" href="density.html">
    <span class="label">Next</span>
    <span class="title">density</span>
  </a>
</div>
<!-- apiref:nav:end -->
