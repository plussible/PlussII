# `quantum::ket`

[Back to Quantum states and operators](../states.md)

A quantum state from its complex amplitudes.

## Signature

```cpp
quantum::Ket quantum::ket(
    pluss::Series amplitudes,
    std::vector<std::int64_t> spaces = {});
```

## What It Does

Wraps complex amplitudes as a state vector. The last axis is the basis of the state; leading axes are a batch of independent states, so one object can hold a whole set of initial conditions or a whole time series. The amplitudes are used as given: use [`quantum::normalize`](normalize.md) to make the norm one. The optional `spaces` records how the basis is built from smaller systems (two qubits are `{2, 2}`), which [`quantum::tensor`](tensor.md) and [`quantum::partial_trace`](partial_trace.md) need.

`quantum::Ket` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `value()` | `Series` | The complex amplitudes, shape `[..., dim]`. |
| `spaces()` | `std::vector<std::int64_t>` | The sizes of the factors of the tensor product the state lives in; their product is `dim`. |
| `size()` | `std::int64_t` | The dimension `dim`. |
| `batch_shape()` | `std::vector<std::int64_t>` | The leading axes: how many independent states. |

## Parameters

`amplitudes`
: A complex `Series` (`Complex64` or `Complex128`), shape `[..., dim]`. Build one from real arrays with `pluss::series::complex(real, imag)`.

`spaces`
: The sizes of the tensor factors, whose product must be `dim`. Empty means one system of size `dim`.

## Returns

A `quantum::Ket`.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the amplitudes have no axis, or `spaces` does not multiply to the length of the last axis.

## Practical Examples

### Example 1

The qubit state {math}`|1\rangle` and the superposition {math}`(|0\rangle + |1\rangle)/\sqrt 2`.

<!-- example: natsci/reference/states/ket_1.cpp -->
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
  out.writeln("size =", one.size(), " amplitudes of |1> =", flat(one.value().real()));
  out.writeln("plus amplitudes =", flat(plus.value().real()), " imaginary parts =", flat(plus.value().imag()));
}
```

Output

```text
size = 2  amplitudes of |1> = [0.0000, 1.0000]
plus amplitudes = [0.7071, 0.7071]  imaginary parts = [0.0000, 0.0000]
```
<!-- /example -->

### Example 2

A complex amplitude: the state {math}`(|0\rangle + i|1\rangle)/\sqrt 2` has an imaginary second amplitude.

<!-- example: natsci/reference/states/ket_2.cpp -->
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
  const auto y = quantum::ket(C(pluss::series::make({s, 0.0}), pluss::series::make({0.0, s})));
  out.writeln("real parts =", flat(y.value().real()), " imaginary parts =", flat(y.value().imag()));
}
```

Output

```text
real parts = [0.7071, 0.0000]  imaginary parts = [0.0000, 0.7071]
```
<!-- /example -->

### Example 3

Two qubits: the Bell state has four amplitudes and two factors of size 2.

<!-- example: natsci/reference/states/ket_3.cpp -->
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
  out.writeln("size =", bell.size(), " spaces =", bell.spaces(), " amplitudes =", flat(bell.value().real()));
}
```

Output

```text
size = 4  spaces = [2, 2]  amplitudes = [0.7071, 0.0000, 0.0000, 0.7071]
```
<!-- /example -->

### Example 4

A batch of three states: the batch shape is `[3]`.

<!-- example: natsci/reference/states/ket_4.cpp -->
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
  const auto re = pluss::series::make({{1.0, 0.0}, {0.0, 1.0}, {s, s}});
  const auto batch = quantum::ket(R(re));
  out.writeln("batch shape =", batch.batch_shape(), " size =", batch.size());
}
```

Output

```text
batch shape = [3]  size = 2
```
<!-- /example -->

### Example 5

A `spaces` that does not multiply to the size is rejected.

<!-- example: natsci/reference/states/ket_5.cpp -->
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
    quantum::ket(R(pluss::series::make({1.0, 0.0, 0.0, 0.0})), {2, 3});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::ket: subsystem product must match the Hilbert axis
```
<!-- /example -->

## See Also

- [`quantum::op`](op.md) is the matching operator.
- [`quantum::normalize`](normalize.md) scales the state to unit norm.
- [`quantum::tensor`](tensor.md) builds a composite state from parts.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="op.html">
    <span class="label">Next</span>
    <span class="title">op</span>
  </a>
</div>
<!-- apiref:nav:end -->
