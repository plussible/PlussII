# `surface::eley_rideal_rate`

[Back to Adsorption and surface reactions](../surface.md)

Rate of a reaction between an adsorbed species and a gas-phase one.

## Signature

```cpp
pluss::Series surface::eley_rideal_rate(
    const pluss::Series& p_a,
    const pluss::Series& p_b,
    const dynamics::Coeff& k_a,
    const dynamics::Coeff& k_rate);
```

## What It Does

The rate {math}`r = k\theta_AP_B = kK_AP_AP_B/(1 + K_AP_A)` of a reaction in which species A, adsorbed on the surface, is struck by species B from the gas, which does not adsorb. The rate is linear in the pressure of B and saturates in that of A, where the surface is full of A. Use [`surface::langmuir_hinshelwood_rate`](langmuir_hinshelwood_rate.md) where both species adsorb.

## Parameters

`p_a`
: The pressure of the adsorbing species A, a `Series` of any shape.

`p_b`
: The pressure of the gas-phase species B, of the same shape (or broadcastable).

`k_a`
: The binding constant of A: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`k_rate`
: The rate constant, per unit pressure of B: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

## Returns

The rate as a `Series` of the broadcast shape.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

The rate doubles when the pressure of B doubles, and the pressure of A at which it reaches half of its limit is 1/K_A.

<!-- example: natsci/reference/surface/eley_rideal_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto pa = pluss::series::full({3}, 1.0, f64);
  const auto pb = pluss::series::make({1.0, 2.0, 4.0});
  out.writeln("rate =", flat(chemistry::surface::eley_rideal_rate(pa, pb, 1.0, 1.0)));
}
```

Output

```text
rate = [0.5000, 1.0000, 2.0000]
```
<!-- /example -->

### Example 2

Saturation in A: the rate at a high pressure of A is {math}`kP_B`, and half of it at {math}`P_A = 1/K_A`.

<!-- example: natsci/reference/surface/eley_rideal_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto pa = pluss::series::make({0.25, 100.0, 1e6});
  const auto pb = pluss::series::full({3}, 2.0, f64);
  out.writeln("rate =", flat(chemistry::surface::eley_rideal_rate(pa, pb, 4.0, 3.0)), " k P_B = 6, half = 3");
}
```

Output

```text
rate = [3.0000, 5.9850, 6.0000]  k P_B = 6, half = 3
```
<!-- /example -->

### Example 3

The rate is the rate constant times the coverage of A times the pressure of B.

<!-- example: natsci/reference/surface/eley_rideal_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto pa = pluss::series::make({0.1, 0.5, 2.0});
  const auto pb = pluss::series::full({3}, 3.0, f64);
  const auto rate = chemistry::surface::eley_rideal_rate(pa, pb, 2.0, 5.0);
  out.writeln("rate =", flat(rate));
  out.writeln("k theta_A P_B =", flat(chemistry::surface::langmuir(pa, 2.0).mul(pb).mul(5.0)));
}
```

Output

```text
rate = [2.50000, 7.50000, 12.00000]
k theta_A P_B = [2.50000, 7.50000, 12.00000]
```
<!-- /example -->

## See Also

- [`surface::langmuir`](langmuir.md) gives the coverage {math}`\theta_A`.
- [`surface::langmuir_hinshelwood_rate`](langmuir_hinshelwood_rate.md) for two adsorbed species.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="langmuir_hinshelwood_rate.html">
    <span class="label">Previous</span>
    <span class="title">langmuir_hinshelwood_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
