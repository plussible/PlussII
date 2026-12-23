# `quantum::apply`

[Back to Quantum states and operators](../states.md)

A sparse operator or a channel applied to a state.

## Signature

```cpp
quantum::Ket quantum::apply(
    const quantum::SparseOp& value,
    const quantum::Ket& state);

quantum::Op quantum::apply(
    const quantum::Channel& map,
    const quantum::Ket& state);

quantum::Op quantum::apply(
    const quantum::Channel& map,
    const quantum::Op& state);
```

## What It Does

Three uses of one name. A sparse operator acts on a state vector and gives a state vector, without making the matrix dense. A channel acts on a state, or on a density matrix, and gives the density matrix after the noise: {math}`\rho \to \sum_k K_k \rho K_k^\dagger`.

## Parameters

`value`
: The `quantum::SparseOp` of the first overload.

`map`
: The `quantum::Channel` of the other two, from [`quantum::channel`](../evolution/channel.md).

`state`
: A `quantum::Ket` (first and second overload) or a density matrix `quantum::Op` (third).

## Returns

A `quantum::Ket` for the sparse operator; a `quantum::Op` (a density matrix) for the channel.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the dimensions of the operator or the channel and the state differ.

## Practical Examples

### Example 1

A sparse {math}`\sigma_x` turns {math}`|0\rangle` into {math}`|1\rangle`.

<!-- example: natsci/reference/states/apply_1.cpp -->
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
  const auto h = quantum::sparse_op(2, pluss::series::make(std::vector<std::int64_t>{0, 1}), pluss::series::make(std::vector<std::int64_t>{1, 0}), R(pluss::series::make({1.0, 1.0})), {}, true);
  out.writeln("amplitudes =", flat(quantum::apply(h, zero).value().real()));
}
```

Output

```text
amplitudes = [0.0000, 1.0000]
```
<!-- /example -->

### Example 2

A bit-flip channel that flips with probability 0.2 acts on {math}`|0\rangle`: the density matrix has the populations 0.8 and 0.2.

<!-- example: natsci/reference/states/apply_2.cpp -->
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
  const double p = 0.2;
  const auto k0 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}}).mul(std::sqrt(1.0 - p))));
  const auto k1 = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}}).mul(std::sqrt(p))));
  const auto flip = quantum::channel({k0, k1});
  const auto rho = quantum::apply(flip, zero);
  out.writeln("rho =", flat(rho.value().real()));
}
```

Output

```text
rho = [0.8000, 0.0000, 0.0000, 0.2000]
```
<!-- /example -->

### Example 3

The same channel on density matrices: the state {math}`|+\rangle` is unchanged by a bit flip, while the imaginary coherence of {math}`(|0\rangle + i|1\rangle)/\sqrt 2` shrinks from 0.5 to {math}`0.5\,(1 - 2p) = 0.3`.

<!-- example: natsci/reference/states/apply_3.cpp -->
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
  const double p = 0.2;
  const auto k0 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}}).mul(std::sqrt(1.0 - p))));
  const auto k1 = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}}).mul(std::sqrt(p))));
  const auto flip = quantum::channel({k0, k1});
  out.writeln("rho of |+> after the channel =", flat(quantum::apply(flip, quantum::density(plus)).value().real()), " (the bit flip leaves |+> unchanged)");
  const auto y = quantum::ket(C(pluss::series::make({s, 0.0}), pluss::series::make({0.0, s})));
  out.writeln("rho of (|0> + i|1>)/sqrt 2 after the channel: imaginary parts =", flat(quantum::apply(flip, quantum::density(y)).value().imag()));
}
```

Output

```text
rho of |+> after the channel = [0.5000, 0.5000, 0.5000, 0.5000]  (the bit flip leaves |+> unchanged)
rho of (|0> + i|1>)/sqrt 2 after the channel: imaginary parts = [0.0000, -0.3000, 0.3000, 0.0000]
```
<!-- /example -->

## See Also

- [`quantum::sparse_op`](sparse_op.md) builds a sparse operator.
- [`quantum::channel`](../evolution/channel.md) builds a channel.
- [`quantum::lindblad`](../evolution/lindblad.md) evolves a state through continuous noise.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="expect.html">
    <span class="label">Previous</span>
    <span class="title">expect</span>
  </a>
  <a class="next-link" href="purity.html">
    <span class="label">Next</span>
    <span class="title">purity</span>
  </a>
</div>
<!-- apiref:nav:end -->
