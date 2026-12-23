# `quantum::sparse_op`

[Back to Quantum states and operators](../states.md)

A large operator stored by its non-zero entries.

## Signature

```cpp
quantum::SparseOp quantum::sparse_op(
    std::int64_t size,
    pluss::Series row_index,
    pluss::Series column_index,
    pluss::Series values,
    std::vector<std::int64_t> spaces = {},
    bool hermitian = false);
```

## What It Does

An operator of dimension `size` given by the rows, columns and values of its non-zero entries. Use it for a Hamiltonian of many levels with few couplings (a chain of sites, a ladder), where a dense matrix would not fit in memory; it is applied to a state by [`quantum::apply`](apply.md) and evolved by [`quantum::schrod`](../evolution/schrod.md) and [`quantum::lindblad`](../evolution/lindblad.md) without ever being made dense.

`quantum::SparseOp` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `size()` | `std::int64_t` | The dimension. |
| `hermitian()` | `bool` | Whether the operator was declared Hermitian. |
| `spaces()` | `std::vector<std::int64_t>` | The sizes of the tensor factors. |

## Parameters

`size`
: The dimension of the operator (it is `size` by `size`).

`row_index`, `column_index`
: Integer `Series` of the same length, the position of each non-zero entry; each in `[0, size)`.

`values`
: A complex `Series` of the same length: the value of each entry.

`spaces`
: The sizes of the tensor factors, whose product must be `size`.

`hermitian`
: Declares that the operator equals its conjugate transpose, which lets the Krylov solver use the cheaper short recurrence. Set it to `true` for a Hamiltonian; it is not checked.

## Returns

A `quantum::SparseOp`.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the three arrays differ in length, an index is out of range.

## Practical Examples

### Example 1

{math}`\sigma_x` as a sparse operator: two entries, at (0, 1) and (1, 0).

<!-- example: natsci/reference/states/sparse_op_1.cpp -->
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
  const auto rows = pluss::series::make(std::vector<std::int64_t>{0, 1});
  const auto cols = pluss::series::make(std::vector<std::int64_t>{1, 0});
  const auto h = quantum::sparse_op(2, rows, cols, R(pluss::series::make({1.0, 1.0})), {}, true);
  out.writeln("size =", h.size(), " hermitian =", h.hermitian());
  out.writeln("sigma_x |0> =", flat(quantum::apply(h, zero).value().real()));
}
```

Output

```text
size = 2  hermitian = true
sigma_x |0> = [0.0, 1.0]
```
<!-- /example -->

### Example 2

A chain of 6 sites with hopping 1 between neighbours: a tridiagonal Hamiltonian with 10 entries. Applied to a particle on the first site it moves the amplitude to the second.

<!-- example: natsci/reference/states/sparse_op_2.cpp -->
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
  const auto rows = pluss::series::make(std::vector<std::int64_t>{0, 1, 1, 2, 2, 3, 3, 4, 4, 5});
  const auto cols = pluss::series::make(std::vector<std::int64_t>{1, 0, 2, 1, 3, 2, 4, 3, 5, 4});
  const auto h = quantum::sparse_op(6, rows, cols, R(pluss::series::full({10}, 1.0, pluss::ScalarType::Float64)), {}, true);
  const auto site0 = quantum::ket(R(pluss::series::make({1.0, 0.0, 0.0, 0.0, 0.0, 0.0})));
  out.writeln("H |site 0> =", flat(quantum::apply(h, site0).value().real()));
}
```

Output

```text
H |site 0> = [0.0, 1.0, 0.0, 0.0, 0.0, 0.0]
```
<!-- /example -->

### Example 3

The sparse form gives the same result as the dense matrix.

<!-- example: natsci/reference/states/sparse_op_3.cpp -->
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
  const auto rows = pluss::series::make(std::vector<std::int64_t>{0, 1});
  const auto cols = pluss::series::make(std::vector<std::int64_t>{1, 0});
  const auto sparse = quantum::sparse_op(2, rows, cols, R(pluss::series::make({1.0, 1.0})), {}, true);
  const auto dense_result = sx.value().matmul(plus.value().unsqueeze(-1)).squeeze(-1);
  out.writeln("sparse =", flat(quantum::apply(sparse, plus).value().real()), " dense =", flat(dense_result.real()));
}
```

Output

```text
sparse = [0.707107, 0.707107]  dense = [0.707107, 0.707107]
```
<!-- /example -->

### Example 4

An index outside the matrix is rejected.

<!-- example: natsci/reference/states/sparse_op_4.cpp -->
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
    quantum::sparse_op(2, pluss::series::make(std::vector<std::int64_t>{0, 2}), pluss::series::make(std::vector<std::int64_t>{0, 1}), R(pluss::series::make({1.0, 1.0})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
math::linear_operator::CooMap: an index lies outside the map dimensions
```
<!-- /example -->

## See Also

- [`quantum::apply`](apply.md) multiplies it onto a state.
- [`quantum::schrod`](../evolution/schrod.md) evolves a state under it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="op.html">
    <span class="label">Previous</span>
    <span class="title">op</span>
  </a>
  <a class="next-link" href="norm.html">
    <span class="label">Next</span>
    <span class="title">norm</span>
  </a>
</div>
<!-- apiref:nav:end -->
