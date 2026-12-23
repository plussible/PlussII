# `quantum::channel`

[Back to Quantum dynamics](../evolution.md)

A noise channel from its Kraus operators.

## Signature

```cpp
quantum::Channel quantum::channel(
    std::vector<quantum::Op> kraus,
    double tolerance = 1e-9);
```

## What It Does

A quantum channel is a map of density matrices {math}`\rho \to \sum_k K_k \rho K_k^\dagger` given by its Kraus operators {math}`K_k`, which must satisfy {math}`\sum_k K_k^\dagger K_k = 1` so that the trace is kept. Use it for a single use of noise (a gate error, a transmission through a lossy line); for noise acting continuously in time use [`quantum::lindblad`](lindblad.md). Apply it with [`quantum::apply`](../states/apply.md).

`quantum::Channel` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `kraus()` | `std::vector<quantum::Op>` | The Kraus operators. |
| `spaces()` | `std::vector<std::int64_t>` | The tensor structure of the space it acts on. |

## Parameters

`kraus`
: The Kraus operators, all of the same size.

`tolerance`
: How far {math}`\sum_k K_k^\dagger K_k` may be from the identity.

## Returns

A `quantum::Channel`.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the list is empty, the operators differ in size, or they do not satisfy the completeness condition within the tolerance.

## Practical Examples

### Example 1

Amplitude damping with {math}`\gamma = 0.3`: an excited atom decays to the ground state with probability 0.3.

<!-- example: natsci/reference/evolution/channel_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <functional>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const auto vec = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto lowering = quantum::op(R(pluss::series::make({{0.0, 1.0}, {0.0, 0.0}})));  // |0><1|: takes the excited level |1> down to |0>
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));
  out.print_defaults(PrintOptions{}.fixed(4));
  const double g = 0.3;
  const auto k0 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, std::sqrt(1.0 - g)}})));
  const auto k1 = quantum::op(R(pluss::series::make({{0.0, std::sqrt(g)}, {0.0, 0.0}})));
  const auto damping = quantum::channel({k0, k1});
  out.writeln("number of Kraus operators =", damping.kraus().size());
  out.writeln("populations after the channel (|0>, |1>) =", flat(quantum::apply(damping, one).value().real().diagonal(0, -2, -1)));
}
```

Output

```text
number of Kraus operators = 2
populations after the channel (|0>, |1>) = [0.3000, 0.7000]
```
<!-- /example -->

### Example 2

Depolarizing noise with probability {math}`p = 0.25`: a pure state keeps the weight {math}`1 - p` and the rest is spread over the three Pauli errors.

<!-- example: natsci/reference/evolution/channel_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <functional>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const auto vec = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto lowering = quantum::op(R(pluss::series::make({{0.0, 1.0}, {0.0, 0.0}})));  // |0><1|: takes the excited level |1> down to |0>
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));
  out.print_defaults(PrintOptions{}.fixed(4));
  const double p = 0.25;
  const auto sy = quantum::op(C(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}}), pluss::series::make({{0.0, -1.0}, {1.0, 0.0}})));
  const auto ident = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  const auto depol = quantum::channel({quantum::op(ident.value().mul(std::sqrt(1.0 - p))), quantum::op(sx.value().mul(std::sqrt(p / 3.0))), quantum::op(sy.value().mul(std::sqrt(p / 3.0))), quantum::op(sz.value().mul(std::sqrt(p / 3.0)))});
  const auto rho = quantum::apply(depol, zero);
  out.writeln("rho =", flat(rho.value().real()), " trace =", flat(quantum::trace(rho).real()));
  out.writeln("purity =", flat(quantum::purity(rho).real()));
}
```

Output

```text
rho = [0.8333, 0.0000, 0.0000, 0.1667]  trace = [1.0000]
purity = [0.7222]
```
<!-- /example -->

### Example 3

The identity channel (a single Kraus operator, the identity) changes nothing.

<!-- example: natsci/reference/evolution/channel_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <functional>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const auto vec = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto lowering = quantum::op(R(pluss::series::make({{0.0, 1.0}, {0.0, 0.0}})));  // |0><1|: takes the excited level |1> down to |0>
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto ident = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  const auto same = quantum::channel({ident});
  out.writeln("rho =", flat(quantum::apply(same, plus).value().real()));
}
```

Output

```text
rho = [0.5000, 0.5000, 0.5000, 0.5000]
```
<!-- /example -->

### Example 4

Kraus operators that do not add up to the identity, and an empty list, are rejected.

<!-- example: natsci/reference/evolution/channel_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <functional>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const auto vec = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto lowering = quantum::op(R(pluss::series::make({{0.0, 1.0}, {0.0, 0.0}})));  // |0><1|: takes the excited level |1> down to |0>
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));
  try {
    quantum::channel({quantum::op(sx.value().mul(0.5))});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    quantum::channel({});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::channel: Kraus operators are not trace preserving
natsci::common::quantum::channel: at least one Kraus operator is required
```
<!-- /example -->

## See Also

- [`quantum::apply`](../states/apply.md) applies a channel to a state.
- [`quantum::lindblad`](lindblad.md) is the continuous-time version.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="schrod.html">
    <span class="label">Previous</span>
    <span class="title">schrod</span>
  </a>
  <a class="next-link" href="lindblad.html">
    <span class="label">Next</span>
    <span class="title">lindblad</span>
  </a>
</div>
<!-- apiref:nav:end -->
