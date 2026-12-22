# `quantum::tensor`

[Back to Quantum states and operators](../states.md)

The joint state or operator of two systems.

## Signature

```cpp
quantum::Ket quantum::tensor(
    const quantum::Ket& left,
    const quantum::Ket& right);

quantum::Op quantum::tensor(
    const quantum::Op& left,
    const quantum::Op& right);
```

## What It Does

The tensor (Kronecker) product: the state of two independent systems, or the operator acting on both. The sizes multiply and the `spaces` lists are joined, so two qubits give `{2, 2}`.

## Parameters

`left`, `right`
: The two states or the two operators. Batch shapes must agree.

## Returns

A `quantum::Ket` or a `quantum::Op` of size `left.size() * right.size()`.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the batch shapes differ.

## Practical Examples

### Example 1

The state {math}`|0\rangle \otimes |1\rangle = |01\rangle` has a single amplitude at index 1.

<!-- example: natsci/reference/states/tensor_1.cpp -->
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
  const auto st = quantum::tensor(zero, one);
  out.writeln("size =", st.size(), " spaces =", st.spaces(), " amplitudes =", flat(st.value().real()));
}
```

Output

```text
size = 4  spaces = [2, 2]  amplitudes = [0.0000, 1.0000, 0.0000, 0.0000]
```
<!-- /example -->

### Example 2

The operator {math}`\sigma_z \otimes \sigma_z` is diagonal with the entries 1, -1, -1, 1.

<!-- example: natsci/reference/states/tensor_2.cpp -->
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
  const auto zz = quantum::tensor(sz, sz);
  out.writeln("diagonal =", flat(zz.value().real().diagonal(0, -2, -1)), " spaces =", zz.spaces());
}
```

Output

```text
diagonal = [1.0000, -1.0000, -1.0000, 1.0000]  spaces = [2, 2]
```
<!-- /example -->

### Example 3

The expectation of a product operator in a product state is the product of the expectations.

<!-- example: natsci/reference/states/tensor_3.cpp -->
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
  const auto st = quantum::tensor(plus, zero);
  const auto xz = quantum::tensor(sx, sz);
  out.writeln("<sx x sz> =", flat(quantum::expect(xz, st).real()), " <sx><sz> =", flat(quantum::expect(sx, plus).real().mul(quantum::expect(sz, zero).real())));
}
```

Output

```text
<sx x sz> = [1.0000]  <sx><sz> = [1.0000]
```
<!-- /example -->

## See Also

- [`quantum::partial_trace`](partial_trace.md) undoes it for a density matrix.
- [`quantum::ket`](ket.md), [`quantum::op`](op.md) build the parts.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="root_fidelity.html">
    <span class="label">Previous</span>
    <span class="title">root_fidelity</span>
  </a>
  <a class="next-link" href="partial_trace.html">
    <span class="label">Next</span>
    <span class="title">partial_trace</span>
  </a>
</div>
<!-- apiref:nav:end -->
