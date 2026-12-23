# `quantum::unitary`

[Back to Quantum dynamics](../evolution.md)

The evolution operator of a Hamiltonian for a time.

## Signature

```cpp
quantum::Op quantum::unitary(
    const quantum::Op& hamiltonian,
    double time,
    double hbar = 1.0);
```

## What It Does

The matrix {math}`U = \exp(-i H t / \hbar)` that carries any state forward by `time` under a constant Hamiltonian. Use it when you want the operator itself, for a gate or to apply to many states; to follow one state through many times use [`quantum::schrod`](schrod.md).

## Parameters

`hamiltonian`
: A Hermitian operator or batch of them.

`time`
: The evolution time; negative runs backwards.

`hbar`
: The reduced Planck constant of the units; the default 1 is the usual scaled unit.

## Returns

A `quantum::Op`, unitary, with the shape and spaces of the Hamiltonian.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the Hamiltonian is not Hermitian.

## Practical Examples

### Example 1

For {math}`H = \tfrac{\omega}{2}\sigma_x` the operator is {math}`\cos(\omega t/2) - i \sin(\omega t/2)\,\sigma_x`. With {math}`\omega = 2` and {math}`t = 1` the diagonal is {math}`\cos 1` and the off-diagonal part is {math}`-i \sin 1`.

<!-- example: natsci/reference/evolution/unitary_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto h = quantum::op(sx.value());
  const auto u = quantum::unitary(h, 1.0).value();
  out.writeln("real part of the diagonal =", flat(u.real().diagonal(0, -2, -1)), " cos 1 =", std::cos(1.0));
  out.writeln("imaginary part of the off-diagonal =", flat(u.imag().select(-2, 0).select(-1, 1)), " -sin 1 =", -std::sin(1.0));
}
```

Output

```text
real part of the diagonal = [0.54030231, 0.54030231]  cos 1 = 0.54030231
imaginary part of the off-diagonal = [-0.84147098]  -sin 1 = -0.84147098
```
<!-- /example -->

### Example 2

The result is unitary: {math}`U^\dagger U` is the identity to rounding.

<!-- example: natsci/reference/evolution/unitary_2.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(3));
  const auto h = quantum::op(sz.value().mul(0.7).add(sx.value().mul(1.3)));
  const auto u = quantum::unitary(h, 2.5);
  const auto check = quantum::dag(u).value().matmul(u.value());
  const auto identity = pluss::series::eye(2, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  out.writeln("largest deviation from the identity =", flat(check.real().sub(identity).abs().amax())[0], " and in the imaginary part", flat(check.imag().abs().amax())[0]);
}
```

Output

```text
largest deviation from the identity = 1.776e-15  and in the imaginary part 0.000e+00
```
<!-- /example -->

### Example 3

With {math}`\hbar = 2` the same time gives half the angle: the diagonal is {math}`\cos(1/2)`.

<!-- example: natsci/reference/evolution/unitary_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto h = quantum::op(sx.value());
  const auto u = quantum::unitary(h, 1.0, 2.0).value();
  out.writeln("diagonal =", flat(u.real().diagonal(0, -2, -1)), " cos 0.5 =", std::cos(0.5));
}
```

Output

```text
diagonal = [0.87758256, 0.87758256]  cos 0.5 = 0.87758256
```
<!-- /example -->

### Example 4

A batch: three Hamiltonians {math}`k\,\sigma_x` with {math}`k = 1, 2, 3` give the diagonals {math}`\cos k`.

<!-- example: natsci/reference/evolution/unitary_4.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto k = vec({1.0, 2.0, 3.0});
  const auto hs = quantum::op(R(sx.value().real().unsqueeze(0).mul(k.reshape({3, 1, 1}))));
  const auto u = quantum::unitary(hs, 1.0).value();
  out.writeln("U[0,0] =", flat(u.real().select(-2, 0).select(-1, 0)), " cos k =", flat(k.cos()));
}
```

Output

```text
U[0,0] = [0.540302, -0.416147, -0.989992]  cos k = [0.540302, -0.416147, -0.989992]
```
<!-- /example -->

### Example 5

An operator that is not Hermitian has no unitary evolution.

<!-- example: natsci/reference/evolution/unitary_5.cpp -->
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
    quantum::unitary(lowering, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::unitary: expected a Hermitian operator
```
<!-- /example -->

## See Also

- [`quantum::schrod`](schrod.md) evolves a state through a list of times.
- [`quantum::dag`](../states/dag.md) of the result is the inverse.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="schrod.html">
    <span class="label">Next</span>
    <span class="title">schrod</span>
  </a>
</div>
<!-- apiref:nav:end -->
