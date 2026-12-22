# `quantum::op`

[Back to Quantum states and operators](../states.md)

A quantum operator from its complex matrix.

## Signature

```cpp
quantum::Op quantum::op(
    pluss::Series values,
    std::vector<std::int64_t> spaces = {});
```

## What It Does

Wraps a complex square matrix as an operator: a Hamiltonian, an observable, a density matrix, a gate. Leading axes are a batch of independent operators. The optional `spaces` records the tensor structure, as in [`quantum::ket`](ket.md).

`quantum::Op` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `value()` | `Series` | The complex matrix, shape `[..., dim, dim]`. |
| `spaces()` | `std::vector<std::int64_t>` | The sizes of the tensor factors; their product is `dim`. |
| `size()` | `std::int64_t` | The dimension `dim`. |
| `batch_shape()` | `std::vector<std::int64_t>` | The leading axes: how many independent operators. |

## Parameters

`values`
: A complex `Series`, shape `[..., dim, dim]`.

`spaces`
: The sizes of the tensor factors, whose product must be `dim`; empty means one system.

## Returns

A `quantum::Op`.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the values are not square in the last two axes, or `spaces` does not multiply to `dim`.

## Practical Examples

### Example 1

The Pauli matrix {math}`\sigma_y` has an imaginary off-diagonal pair.

<!-- example: natsci/reference/states/op_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  out.writeln("size =", sy.size(), " real =", flat(sy.value().real()), " imaginary =", flat(sy.value().imag()));
}
```

Output

```text
size = 2  real = [0.0, 0.0, 0.0, 0.0]  imaginary = [0.0, -1.0, 1.0, 0.0]
```
<!-- /example -->

### Example 2

A two-qubit operator on the four-dimensional space: the controlled-NOT gate.

<!-- example: natsci/reference/states/op_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto cnot = quantum::op(R(pluss::series::make({{1.0, 0.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 1.0}, {0.0, 0.0, 1.0, 0.0}})), {2, 2});
  out.writeln("size =", cnot.size(), " spaces =", cnot.spaces());
}
```

Output

```text
size = 4  spaces = [2, 2]
```
<!-- /example -->

### Example 3

A batch of three operators: the matrices {math}`\sigma_z` scaled by 1, 2 and 3.

<!-- example: natsci/reference/states/op_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto base = pluss::series::make({{1.0, 0.0}, {0.0, -1.0}});
  const auto scaled = base.unsqueeze(0).mul(pluss::series::make({1.0, 2.0, 3.0}).reshape({3, 1, 1}));
  const auto batch = quantum::op(R(scaled));
  out.writeln("batch shape =", batch.batch_shape(), " size =", batch.size());
}
```

Output

```text
batch shape = [3]  size = 2
```
<!-- /example -->

### Example 4

A matrix that is not square is rejected.

<!-- example: natsci/reference/states/op_4.cpp -->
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
    quantum::op(R(pluss::series::make({{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::op: values must have shape [..., N, N]
```
<!-- /example -->

## See Also

- [`quantum::dag`](dag.md) is the conjugate transpose.
- [`quantum::tensor`](tensor.md) combines operators of different systems.
- [`quantum::is_herm`](is_herm.md) checks that a matrix is a valid observable.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ket.html">
    <span class="label">Previous</span>
    <span class="title">ket</span>
  </a>
  <a class="next-link" href="sparse_op.html">
    <span class="label">Next</span>
    <span class="title">sparse_op</span>
  </a>
</div>
<!-- apiref:nav:end -->
