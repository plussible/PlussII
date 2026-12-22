# `quantum::partial_trace`

[Back to Quantum states and operators](../states.md)

The state of a part of a composite system.

## Signature

```cpp
quantum::Op quantum::partial_trace(
    const quantum::Op& state,
    std::vector<std::int64_t> keep);
```

## What It Does

Traces out every tensor factor of a density matrix except the ones listed in `keep`, leaving the state of that part alone. The factors are the entries of `spaces`, counted from 0. The state must have been built with `spaces`, as in the Bell state of [`quantum::ket`](ket.md).

## Parameters

`state`
: A density matrix with `spaces` set.

`keep`
: The positions in `spaces` of the factors to keep.

## Returns

A `quantum::Op`, the reduced density matrix, with the spaces of the kept factors.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when `keep` is empty or names a position that does not exist, or the state has no tensor structure.

## Practical Examples

### Example 1

One qubit of the Bell pair is the maximally mixed state: the matrix is half the identity.

<!-- example: natsci/reference/states/partial_trace_1.cpp -->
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
  out.writeln("reduced =", flat(reduced.value().real()), " size =", reduced.size());
}
```

Output

```text
reduced = [0.5000, 0.0000, 0.0000, 0.5000]  size = 2
```
<!-- /example -->

### Example 2

A product state loses nothing by the reduction: the first qubit of {math}`|+\rangle \otimes |0\rangle` is {math}`|+\rangle`.

<!-- example: natsci/reference/states/partial_trace_2.cpp -->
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
  const auto rho = quantum::density(quantum::tensor(plus, zero));
  const auto first = quantum::partial_trace(rho, {0});
  out.writeln("first =", flat(first.value().real()), " purity =", flat(quantum::purity(first).real()));
  const auto second = quantum::partial_trace(rho, {1});
  out.writeln("second =", flat(second.value().real()));
}
```

Output

```text
first = [0.5000, 0.5000, 0.5000, 0.5000]  purity = [1.0000]
second = [1.0000, 0.0000, 0.0000, 0.0000]
```
<!-- /example -->

### Example 3

Keeping every factor leaves the matrix as it was.

<!-- example: natsci/reference/states/partial_trace_3.cpp -->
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
  const auto rho = quantum::density(bell);
  const auto all = quantum::partial_trace(rho, {0, 1});
  out.writeln("largest difference =", flat(all.value().sub(rho.value()).abs().amax())[0]);
}
```

Output

```text
largest difference = 0.000e+00
```
<!-- /example -->

### Example 4

A factor that does not exist, and a state without tensor structure, are rejected.

<!-- example: natsci/reference/states/partial_trace_4.cpp -->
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
    quantum::partial_trace(quantum::density(bell), {2});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    quantum::partial_trace(quantum::density(plus), {0});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::partial_trace: kept subsystem index is out of range
```
<!-- /example -->

## See Also

- [`quantum::tensor`](tensor.md) builds a composite state.
- [`quantum::entropy`](entropy.md) of the reduced state measures entanglement.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tensor.html">
    <span class="label">Previous</span>
    <span class="title">tensor</span>
  </a>
</div>
<!-- apiref:nav:end -->
