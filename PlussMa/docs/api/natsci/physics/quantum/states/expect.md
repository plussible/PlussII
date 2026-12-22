# `quantum::expect`

[Back to Quantum states and operators](../states.md)

The expectation value of an observable.

## Signature

```cpp
pluss::Series quantum::expect(
    const quantum::Op& observable,
    const quantum::Ket& state);

pluss::Series quantum::expect(
    const quantum::Op& observable,
    const quantum::Op& state);
```

## What It Does

The mean outcome of measuring an observable: {math}`\langle\psi|A|\psi\rangle` for a pure state, and {math}`\mathrm{tr}(\rho A)` for a density matrix. Use the second form for mixed states.

## Parameters

`observable`
: The operator {math}`A`, Hermitian for a real mean.

`state`
: A `quantum::Ket` for the first overload, a density matrix `quantum::Op` for the second. The batch shapes are combined.

## Returns

A `Series` of the batch shape: real for a Hermitian observable.

## Errors

Raises `pluss::Error` (message beginning `natsci::common::quantum::`) when the dimensions differ.

## Practical Examples

### Example 1

{math}`\langle\sigma_z\rangle` is 1 in {math}`|0\rangle`, -1 in {math}`|1\rangle` and 0 in {math}`|+\rangle`.

<!-- example: natsci/reference/states/expect_1.cpp -->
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
  out.writeln("|0> =", flat(quantum::expect(sz, zero).real()), " |1> =", flat(quantum::expect(sz, one).real()), " |+> =", flat(quantum::expect(sz, plus).real()));
}
```

Output

```text
|0> = [1.0000]  |1> = [-1.0000]  |+> = [0.0000]
```
<!-- /example -->

### Example 2

{math}`\langle\sigma_x\rangle` in {math}`|+\rangle` is 1.

<!-- example: natsci/reference/states/expect_2.cpp -->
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
  out.writeln("<sx> in |+> =", flat(quantum::expect(sx, plus).real()), " <sy> in |+> =", flat(quantum::expect(sy, plus).real()));
}
```

Output

```text
<sx> in |+> = [1.0000]  <sy> in |+> = [0.0000]
```
<!-- /example -->

### Example 3

A mixed state: the equal mixture of {math}`|0\rangle` and {math}`|1\rangle` has {math}`\langle\sigma_z\rangle = 0`.

<!-- example: natsci/reference/states/expect_3.cpp -->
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
  const auto rho = quantum::op(quantum::density(zero).value().mul(0.5).add(quantum::density(one).value().mul(0.5)));
  out.writeln("<sz> =", flat(quantum::expect(sz, rho).real()), " purity =", flat(quantum::purity(rho).real()));
}
```

Output

```text
<sz> = [0.0000]  purity = [0.5000]
```
<!-- /example -->

### Example 4

A batch of three states: the expectation of {math}`\sigma_z` is {math}`\cos\theta` for the state {math}`\cos(\theta/2)|0\rangle + \sin(\theta/2)|1\rangle`.

<!-- example: natsci/reference/states/expect_4.cpp -->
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
  const auto theta = pluss::series::make({0.0, 1.0, 2.0});
  const auto half = theta.mul(0.5).unsqueeze(-1);
  const auto amps = half.cos().mul(pluss::series::make({1.0, 0.0})).add(half.sin().mul(pluss::series::make({0.0, 1.0})));
  out.writeln("<sz> =", flat(quantum::expect(sz, quantum::ket(R(amps))).real()), " cos theta =", flat(theta.cos()));
}
```

Output

```text
<sz> = [1.000000, 0.540302, -0.416147]  cos theta = [1.000000, 0.540302, -0.416147]
```
<!-- /example -->

## See Also

- [`quantum::density`](density.md) builds the matrix of a pure state.
- [`quantum::prob`](prob.md) gives the full distribution of the outcomes in the basis.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="density.html">
    <span class="label">Previous</span>
    <span class="title">density</span>
  </a>
  <a class="next-link" href="apply.html">
    <span class="label">Next</span>
    <span class="title">apply</span>
  </a>
</div>
<!-- apiref:nav:end -->
