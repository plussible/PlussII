# `quantum::ground`

[Back to Quantum states and operators](../states.md)

The lowest-energy state of a Hamiltonian.

## Signature

```cpp
quantum::Ket quantum::ground(
    const quantum::Op& value,
    double tolerance = 1e-9);
```

## What It Does

The eigenvector of the smallest eigenvalue of a Hermitian operator: the ground state of a Hamiltonian. It is the first column of the eigenvectors of [`quantum::spectrum`](spectrum.md) as a normalized state.

## Parameters

`value`
: A Hermitian operator or batch of them.

`tolerance`
: How far from Hermitian the operator may be.

## Returns

A `quantum::Ket` of unit norm.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the operator is not Hermitian within the tolerance.

## Practical Examples

### Example 1

The ground state of {math}`H = -\sigma_x` is {math}`|+\rangle`, with energy -1.

<!-- example: natsci/reference/states/ground_1.cpp -->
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
  const auto h = quantum::op(sx.value().neg());
  const auto g = quantum::ground(h);
  out.writeln("probabilities =", flat(quantum::prob(g)), " energy =", flat(quantum::expect(h, g).real()));
}
```

Output

```text
probabilities = [0.5000, 0.5000]  energy = [-1.0000]
```
<!-- /example -->

### Example 2

The energy of the ground state is the lowest level of the spectrum.

<!-- example: natsci/reference/states/ground_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto h = quantum::op(sz.value().mul(0.5).add(sx.value().mul(1.0)));
  out.writeln("ground energy =", flat(quantum::expect(h, quantum::ground(h)).real()), " lowest level =", flat(quantum::spectrum(h).values.select(-1, 0)));
}
```

Output

```text
ground energy = [-1.11803399]  lowest level = [-1.11803399]
```
<!-- /example -->

### Example 3

Two qubits with an Ising coupling, {math}`H = -\sigma_z \otimes \sigma_z`: the ground state has the two spins aligned and energy -1.

<!-- example: natsci/reference/states/ground_3.cpp -->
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
  const auto h = quantum::op(zz.value().neg(), {2, 2});
  const auto g = quantum::ground(h);
  out.writeln("energy =", flat(quantum::expect(h, g).real()), " norm =", flat(quantum::norm(g)));
}
```

Output

```text
energy = [-1.0000]  norm = [1.0000]
```
<!-- /example -->

## See Also

- [`quantum::spectrum`](spectrum.md) gives all the levels.
- [`quantum::expect`](expect.md) gives the energy of the state.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="spectrum.html">
    <span class="label">Previous</span>
    <span class="title">spectrum</span>
  </a>
  <a class="next-link" href="entropy.html">
    <span class="label">Next</span>
    <span class="title">entropy</span>
  </a>
</div>
<!-- apiref:nav:end -->
