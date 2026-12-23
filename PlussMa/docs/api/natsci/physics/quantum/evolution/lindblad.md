# `quantum::lindblad`

[Back to Quantum dynamics](../evolution.md)

A density matrix evolved with noise acting continuously.

## Signature

```cpp
quantum::Op quantum::lindblad(
    const quantum::Op& hamiltonian,
    const quantum::Op& initial,
    const pluss::Series& times,
    const std::vector<quantum::Op>& collapse = {},
    const quantum::SolveOptions& options = {});

quantum::Op quantum::lindblad(
    const quantum::OpFn& hamiltonian,
    const quantum::Op& initial,
    const pluss::Series& times,
    const quantum::CollapseFn& collapse = {},
    const quantum::SolveOptions& options = {});

quantum::Op quantum::lindblad(
    const quantum::SparseOp& hamiltonian,
    const quantum::Op& initial,
    const pluss::Series& times,
    const std::vector<quantum::SparseOp>& collapse = {},
    const quantum::SolveOptions& options = {});
```

## What It Does

Solves the master equation {math}`\dot\rho = -\tfrac{i}{\hbar}[H, \rho] + \sum_k \left(L_k \rho L_k^\dagger - \tfrac12\{L_k^\dagger L_k, \rho\}\right)` for an open system: the coherent motion of the Hamiltonian plus the loss, decay and dephasing of the collapse operators {math}`L_k` (the rate is inside the operator: {math}`L = \sqrt\gamma\,A`). The result is the density matrix at every requested time. The three overloads take a constant matrix, a function of time (`H(t)` and the list of collapse operators at time `t`), or sparse operators.

## Parameters

`hamiltonian`
: A constant `quantum::Op`, a function `quantum::OpFn`, or a `quantum::SparseOp`.

`initial`
: The density matrix at the first of the `times`, from [`quantum::density`](../states/density.md).

`times`
: A real `Series` of times, rank one and not decreasing; the first is the time of `initial`.

`collapse`
: The collapse operators {math}`L_k`: a vector of operators, a function `quantum::CollapseFn` (`std::function<std::vector<quantum::Op>(double)>`), or a vector of sparse operators. Empty gives plain Schrodinger evolution.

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

A `quantum::Op` of shape `[times, dim, dim]`: the density matrix at each time.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the sizes differ, the times are not rank one, or the solver exhausts `max_steps`.

## Practical Examples

### Example 1

Spontaneous decay: with no Hamiltonian and the collapse operator {math}`\sqrt\gamma\,|0\rangle\langle 1|`, the excited population falls as {math}`e^{-\gamma t}`.

<!-- example: natsci/reference/evolution/lindblad_1.cpp -->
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
  const double gamma = 0.8;
  const auto h = quantum::op(sz.value().mul(0.0));
  const auto collapse = std::vector<quantum::Op>{quantum::op(lowering.value().mul(std::sqrt(gamma)))};
  const auto times = vec({0.0, 0.5, 1.0, 2.0, 3.0});
  quantum::SolveOptions options;
  options.steps_per_span = 64;
  const auto rho = quantum::lindblad(h, quantum::density(one), times, collapse, options);
  out.writeln("excited population =", flat(rho.value().real().select(-2, 1).select(-1, 1)));
  out.writeln("exp(-gamma t)      =", flat(times.mul(-gamma).exp()));
}
```

Output

```text
excited population = [1.000000, 0.670320, 0.449329, 0.201897, 0.090718]
exp(-gamma t)      = [1.000000, 0.670320, 0.449329, 0.201897, 0.090718]
```
<!-- /example -->

### Example 2

Dephasing: the collapse operator {math}`\sqrt\kappa\,\sigma_z` leaves the populations alone and makes the coherence of {math}`|+\rangle` fall as {math}`e^{-2\kappa t}`.

<!-- example: natsci/reference/evolution/lindblad_2.cpp -->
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
  const double kappa = 0.25;
  const auto h = quantum::op(sz.value().mul(0.0));
  const auto collapse = std::vector<quantum::Op>{quantum::op(sz.value().mul(std::sqrt(kappa)))};
  const auto times = vec({0.0, 1.0, 2.0, 4.0});
  quantum::SolveOptions options;
  options.steps_per_span = 64;
  const auto rho = quantum::lindblad(h, quantum::density(plus), times, collapse, options);
  out.writeln("coherence  =", flat(rho.value().real().select(-2, 0).select(-1, 1)));
  out.writeln("0.5 exp(-2 kappa t) =", flat(times.mul(-2.0 * kappa).exp().mul(0.5)));
  out.writeln("populations stay =", flat(rho.value().real().select(-2, 0).select(-1, 0)));
}
```

Output

```text
coherence  = [0.500000, 0.303265, 0.183940, 0.067668]
0.5 exp(-2 kappa t) = [0.500000, 0.303265, 0.183940, 0.067668]
populations stay = [0.500000, 0.500000, 0.500000, 0.500000]
```
<!-- /example -->

### Example 3

A driven, decaying atom reaches a steady state: with {math}`H = \tfrac{\Omega}{2}\sigma_x`, {math}`\Omega = 1` and decay rate {math}`\gamma = 1`, the excited population tends to {math}`\Omega^2/(2\Omega^2 + \gamma^2) = 1/3`.

<!-- example: natsci/reference/evolution/lindblad_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto h = quantum::op(sx.value().mul(0.5));
  const auto collapse = std::vector<quantum::Op>{lowering};
  quantum::SolveOptions options;
  options.steps_per_span = 200;
  const auto rho = quantum::lindblad(h, quantum::density(zero), vec({0.0, 10.0, 20.0}), collapse, options);
  out.writeln("excited population at times 0, 10, 20 =", flat(rho.value().real().select(-2, 1).select(-1, 1)), " steady state 1/3 =", 1.0 / 3.0);
  out.writeln("trace =", flat(quantum::trace(quantum::op(rho.value())).real()));
}
```

Output

```text
excited population at times 0, 10, 20 = [0.00000, 0.33355, 0.33333]  steady state 1/3 = 0.33333
trace = [1.00000, 1.00000, 1.00000]
```
<!-- /example -->

### Example 4

The function overload: the same decay with the Hamiltonian and the collapse operators given as functions of time.

<!-- example: natsci/reference/evolution/lindblad_4.cpp -->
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
  const double gamma = 0.8;
  const quantum::OpFn none = [&](double) { return quantum::op(sz.value().mul(0.0)); };
  const quantum::CollapseFn decay = [&](double) { return std::vector<quantum::Op>{quantum::op(lowering.value().mul(std::sqrt(gamma)))}; };
  const auto times = vec({0.0, 1.0, 2.0});
  quantum::SolveOptions options;
  options.steps_per_span = 64;
  const auto rho = quantum::lindblad(none, quantum::density(one), times, decay, options);
  out.writeln("excited population =", flat(rho.value().real().select(-2, 1).select(-1, 1)), " exp(-gamma t) =", flat(times.mul(-gamma).exp()));
}
```

Output

```text
excited population = [1.000000, 0.449329, 0.201897]  exp(-gamma t) = [1.000000, 0.449329, 0.201897]
```
<!-- /example -->

### Example 5

The sparse overload: the same decay with sparse operators.

<!-- example: natsci/reference/evolution/lindblad_5.cpp -->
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
  const double gamma = 0.8;
  const auto rows = pluss::series::make(std::vector<std::int64_t>{0});
  const auto cols = pluss::series::make(std::vector<std::int64_t>{1});
  const auto h = quantum::sparse_op(2, pluss::series::make(std::vector<std::int64_t>{0}), pluss::series::make(std::vector<std::int64_t>{0}), R(pluss::series::make({0.0})), {}, true);
  const auto l = quantum::sparse_op(2, rows, cols, R(pluss::series::make({std::sqrt(gamma)})));
  const auto times = vec({0.0, 1.0, 2.0});
  quantum::SolveOptions options;
  options.steps_per_span = 64;
  const auto rho = quantum::lindblad(h, quantum::density(one), times, {l}, options);
  out.writeln("excited population =", flat(rho.value().real().select(-2, 1).select(-1, 1)), " exp(-gamma t) =", flat(times.mul(-gamma).exp()));
}
```

Output

```text
excited population = [1.000000, 0.449329, 0.201897]  exp(-gamma t) = [1.000000, 0.449329, 0.201897]
```
<!-- /example -->

### Example 6

A collapse operator of the wrong size is rejected.

<!-- example: natsci/reference/evolution/lindblad_6.cpp -->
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
  const auto h = quantum::op(sz.value().mul(0.0));
  const auto wrong = quantum::op(R(pluss::series::make({{0.0, 1.0, 0.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}})));
  try {
    quantum::lindblad(h, quantum::density(one), vec({0.0, 1.0}), {wrong});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::common::quantum::lindblad: operators must describe the same Hilbert space
```
<!-- /example -->

## See Also

- [`quantum::channel`](channel.md) is a single use of noise.
- [`quantum::schrod`](schrod.md) is the noise-free evolution of a state vector.
- [`quantum::purity`](../states/purity.md), [`quantum::entropy`](../states/entropy.md) show how mixed the state became.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="channel.html">
    <span class="label">Previous</span>
    <span class="title">channel</span>
  </a>
</div>
<!-- apiref:nav:end -->
