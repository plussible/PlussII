# `quantum::schrod`

[Back to Quantum dynamics](../evolution.md)

A state evolved under the Schrodinger equation at a list of times.

## Signature

```cpp
quantum::Ket quantum::schrod(
    const quantum::Op& hamiltonian,
    const quantum::Ket& initial,
    const pluss::Series& times,
    double hbar = 1.0);

quantum::Ket quantum::schrod(
    const quantum::OpFn& hamiltonian,
    const quantum::Ket& initial,
    const pluss::Series& times,
    const quantum::SolveOptions& options = {});

quantum::Ket quantum::schrod(
    const quantum::SparseOp& hamiltonian,
    const quantum::Ket& initial,
    const pluss::Series& times,
    const quantum::SolveOptions& options = {});
```

## What It Does

Solves {math}`i\hbar\,\partial_t|\psi\rangle = H|\psi\rangle` from `initial` and returns the state at every requested time. With a constant matrix the answer is exact (one unitary per time). With a function `H(t)` the equation is integrated numerically with the method of the options. With a sparse operator the state never leaves vector form, so the number of levels can be large. `initial` is the state at the first of the `times`, so the first row of the result is `initial`; the others are evolved for the differences from the first time (for a function `H(t)` the Hamiltonian is evaluated at the times themselves). The times must not decrease.

## Parameters

`hamiltonian`
: A constant `quantum::Op`; a function `quantum::OpFn` (`std::function<quantum::Op(double)>`) returning the Hamiltonian at a time; or a `quantum::SparseOp`.

`initial`
: The state at the first of the `times`.

`times`
: A real `Series` of times, rank one and not decreasing; the first is the time of `initial`.

`hbar`
: The reduced Planck constant, for the constant-matrix overload.

`options`
: `quantum::SolveOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `method` | `quantum::SolveMethod` | `RK4` | The integrator: `RK4` fixed-step fourth order, `RK45` adaptive Runge-Kutta controlled by the tolerances, `ImplicitMidpoint` the implicit rule that keeps the norm exactly (use it for stiff or very long runs), `Krylov` the exponential of the operator by a Krylov subspace (use it for a sparse operator of many levels). |
| `steps_per_span` | `std::int64_t` | 16 | Fixed steps between two requested times, for `RK4` and `ImplicitMidpoint`; raise it for accuracy. |
| `hbar` | `double` | 1 | The reduced Planck constant of the units. |
| `relative_tolerance`, `absolute_tolerance` | `double` | 1e-7, 1e-10 | The error control of `RK45`. |
| `initial_step`, `minimum_step`, `maximum_step` | `double` | 0, 0, infinity | Limits on the adaptive step; 0 lets the solver choose. |
| `max_steps` | `std::int64_t` | 100000 | The most adaptive steps before the solver gives up. |
| `linear` | `pluss::subsp::math::krylov::GmresOptions` | defaults | The linear solver used by `ImplicitMidpoint`. |

## Returns

A `quantum::Ket` of shape `[times, dim]`: the state at each time, with the spaces of `initial`.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the sizes of the Hamiltonian and the state differ, the times are not a decreasing-free rank-one series, or the solver exhausts `max_steps`.

## Practical Examples

### Example 1

Rabi oscillation: {math}`H = \sigma_x` (that is {math}`\omega = 2`) drives {math}`|0\rangle` to {math}`|1\rangle` with the probability {math}`\sin^2 t`.

<!-- example: natsci/reference/evolution/schrod_1.cpp -->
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
  const auto times = vec({0.0, 0.5, 1.0, 1.5, std::numbers::pi / 2.0, std::numbers::pi});
  const auto states = quantum::schrod(sx, zero, times);
  out.writeln("probability of |1> =", flat(quantum::prob(states).select(-1, 1)));
  out.writeln("sin^2 t            =", flat(times.sin().square()));
  out.writeln("norm               =", flat(quantum::norm(states)));
}
```

Output

```text
probability of |1> = [0.000000, 0.229849, 0.708073, 0.994996, 1.000000, 0.000000]
sin^2 t            = [0.000000, 0.229849, 0.708073, 0.994996, 1.000000, 0.000000]
norm               = [1.000000, 1.000000, 1.000000, 1.000000, 1.000000, 1.000000]
```
<!-- /example -->

### Example 2

A Hamiltonian that depends on time: {math}`H(t) = \cos t\;\sigma_x` commutes with itself at all times, so the exact answer is {math}`P = \sin^2(\sin t)`. The default fixed-step solver with 16 steps per interval is already close; raising `steps_per_span` brings it closer.

<!-- example: natsci/reference/evolution/schrod_2.cpp -->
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
  const quantum::OpFn driven = [&](double t) { return quantum::op(sx.value().mul(std::cos(t))); };
  const auto times = vec({0.0, 1.0, 2.0, 3.0});
  const auto exact = times.sin().sin().square();
  for (std::int64_t steps : {16, 64}) {
    quantum::SolveOptions options;
    options.steps_per_span = steps;
    const auto states = quantum::schrod(driven, zero, times, options);
    out.writeln(steps, "steps per interval: largest error =", flat(quantum::prob(states).select(-1, 1).sub(exact).abs().amax())[0]);
  }
}
```

Output

```text
16 steps per interval: largest error = 6.900e-08
64 steps per interval: largest error = 2.501e-10
```
<!-- /example -->

### Example 3

A sparse Hamiltonian by the Krylov method: a particle hopping on a chain of 6 sites, started on the first site. The probability of each site at time 2.

<!-- example: natsci/reference/evolution/schrod_3.cpp -->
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
  const auto rows = pluss::series::make(std::vector<std::int64_t>{0, 1, 1, 2, 2, 3, 3, 4, 4, 5});
  const auto cols = pluss::series::make(std::vector<std::int64_t>{1, 0, 2, 1, 3, 2, 4, 3, 5, 4});
  const auto h = quantum::sparse_op(6, rows, cols, R(pluss::series::full({10}, 1.0, pluss::ScalarType::Float64)), {}, true);
  const auto site0 = quantum::ket(R(pluss::series::make({1.0, 0.0, 0.0, 0.0, 0.0, 0.0})));
  quantum::SolveOptions options;
  options.method = quantum::SolveMethod::Krylov;
  const auto states = quantum::schrod(h, site0, vec({0.0, 2.0}), options);
  out.writeln("probabilities at time 2 =", flat(quantum::prob(states).select(0, 1)));
  out.writeln("total probability =", flat(quantum::norm(states).square()));
}
```

Output

```text
probabilities at time 2 = [0.0011, 0.1326, 0.4161, 0.3172, 0.1063, 0.0267]
total probability = [1.0000, 1.0000]
```
<!-- /example -->

### Example 4

Two methods for the same sparse chain: the Krylov exponential and the adaptive Runge-Kutta method, with a tight tolerance, agree.

<!-- example: natsci/reference/evolution/schrod_4.cpp -->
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
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };
  const auto vec = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto rows = pluss::series::make(std::vector<std::int64_t>{0, 1, 1, 2, 2, 3, 3, 4, 4, 5});
  const auto cols = pluss::series::make(std::vector<std::int64_t>{1, 0, 2, 1, 3, 2, 4, 3, 5, 4});
  const auto h = quantum::sparse_op(6, rows, cols, R(pluss::series::full({10}, 1.0, pluss::ScalarType::Float64)), {}, true);
  const auto site0 = quantum::ket(R(pluss::series::make({1.0, 0.0, 0.0, 0.0, 0.0, 0.0})));
  const auto times = vec({0.0, 2.0});
  quantum::SolveOptions krylov;
  krylov.method = quantum::SolveMethod::Krylov;
  quantum::SolveOptions adaptive;
  adaptive.method = quantum::SolveMethod::RK45;
  adaptive.relative_tolerance = 1e-10;
  adaptive.absolute_tolerance = 1e-12;
  const auto a = quantum::schrod(h, site0, times, krylov);
  const auto b = quantum::schrod(h, site0, times, adaptive);
  out.writeln("largest difference between the Krylov and the adaptive Runge-Kutta amplitudes =", flat(a.value().sub(b.value()).abs().amax())[0]);
}
```

Output

```text
largest difference between the Krylov and the adaptive Runge-Kutta amplitudes = 1.588e-11
```
<!-- /example -->

### Example 5

A state of the wrong size for the Hamiltonian is rejected.

<!-- example: natsci/reference/evolution/schrod_5.cpp -->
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
    quantum::schrod(sx, quantum::ket(R(pluss::series::make({1.0, 0.0, 0.0}))), vec({0.0, 1.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::schrod: operator and state must describe the same Hilbert space
```
<!-- /example -->

## See Also

- [`quantum::unitary`](unitary.md) is the single-step operator.
- [`quantum::lindblad`](lindblad.md) adds dissipation.
- [`quantum::prob`](../states/prob.md), [`quantum::expect`](../states/expect.md) read the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unitary.html">
    <span class="label">Previous</span>
    <span class="title">unitary</span>
  </a>
  <a class="next-link" href="channel.html">
    <span class="label">Next</span>
    <span class="title">channel</span>
  </a>
</div>
<!-- apiref:nav:end -->
