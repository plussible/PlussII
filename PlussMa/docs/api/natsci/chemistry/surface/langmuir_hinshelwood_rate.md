# `surface::langmuir_hinshelwood_rate`

[Back to Adsorption and surface reactions](../surface.md)

Rate of a surface reaction between two competitively adsorbed species.

## Signature

```cpp
pluss::Series surface::langmuir_hinshelwood_rate(
    const pluss::Series& p_a,
    const pluss::Series& p_b,
    const dynamics::Coeff& k_a,
    const dynamics::Coeff& k_b,
    const dynamics::Coeff& k_rate);
```

## What It Does

The rate {math}`r = k\theta_A\theta_B = k K_AP_AK_BP_B/(1 + K_AP_A + K_BP_B)^2` of a reaction between two species that adsorb on the same sites and react there. It rises with the pressure of one gas, then falls as that gas crowds the other from the surface: for fixed {math}`P_B` the rate is greatest where {math}`K_AP_A = 1 + K_BP_B`. Use [`surface::eley_rideal_rate`](eley_rideal_rate.md) where only one species adsorbs.

## Parameters

`p_a`
: The pressure of species A, a `Series` of any shape.

`p_b`
: The pressure of species B, of the same shape (or broadcastable).

`k_a`
: The binding constant of A, the inverse of the pressure unit: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`k_b`
: The binding constant of B: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

`k_rate`
: The rate constant of the surface reaction: a number, or a `Series` that gives one value per lane (it must broadcast with the pressures).

## Returns

The rate as a `Series` of the broadcast shape, in the unit of `k_rate`.

## Errors

Raises no error of its own.

## Practical Examples

### Example 1

The rate against the pressure of A for K_A = K_B = 1 and P_B = 3: the maximum is at {math}`K_AP_A = 1 + K_BP_B = 4`, where the rate is {math}`k\,b/(4(1+b))` with {math}`b = K_BP_B = 3`.

<!-- example: natsci/reference/surface/langmuir_hinshelwood_rate_1.cpp -->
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
  const auto pa = pluss::series::arange(0, 81, 1, f64).mul(0.1);
  const auto rate = chemistry::surface::langmuir_hinshelwood_rate(pa, pluss::series::full({81}, 3.0, f64), 1.0, 1.0, 1.0);
  const auto best = rate.eq(rate.amax()).to(f64);
  out.writeln("largest rate =", flat(rate.amax())[0], " at P_A =", flat(pa.mul(best).sum().div(best.sum()))[0]);
  out.writeln("exact: P_A = 4, rate =", 3.0 / (4.0 * 4.0));
}
```

Output

```text
largest rate = 0.1875  at P_A = 4.0000
exact: P_A = 4, rate = 0.1875
```
<!-- /example -->

### Example 2

At a very high pressure of A the surface is full of A and the rate falls toward zero.

<!-- example: natsci/reference/surface/langmuir_hinshelwood_rate_2.cpp -->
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
  const auto pa = pluss::series::make({1.0, 10.0, 100.0, 1000.0});
  const auto rate = chemistry::surface::langmuir_hinshelwood_rate(pa, pluss::series::full({4}, 1.0, f64), 1.0, 1.0, 1.0);
  out.writeln("rate =", flat(rate));
}
```

Output

```text
rate = [0.11111, 0.06944, 0.00961, 0.00100]
```
<!-- /example -->

### Example 3

Rate constants and binding constants for lanes: three temperatures with an Arrhenius rate constant. The rate is the product of the rate constant and {math}`\theta_A\theta_B`.

<!-- example: natsci/reference/surface/langmuir_hinshelwood_rate_3.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto t = pluss::series::make({400.0, 500.0, 600.0});
  const auto k_rate = t.mul(gas_constant).reciprocal().mul(-50000.0).exp().mul(1e6);
  const auto pa = pluss::series::full({3}, 1.0, f64), pb = pluss::series::full({3}, 2.0, f64);
  const auto rate = chemistry::surface::langmuir_hinshelwood_rate(pa, pb, 2.0, 0.5, k_rate);
  const auto theta = chemistry::surface::langmuir_competitive(pa.unsqueeze(-1).unite(std::vector<pluss::Series>{pb.unsqueeze(-1)}, -1), pluss::series::make({2.0, 0.5}));
  out.writeln("rate =", flat(rate));
  out.writeln("k theta_A theta_B =", flat(k_rate.mul(theta.select(1, 0)).mul(theta.select(1, 1))));
}
```

Output

```text
rate = [3.6958e-02, 7.4739e-01, 5.5476e+00]
k theta_A theta_B = [3.6958e-02, 7.4739e-01, 5.5476e+00]
```
<!-- /example -->

## See Also

- [`surface::langmuir_competitive`](langmuir_competitive.md) gives the coverages that enter.
- [`surface::eley_rideal_rate`](eley_rideal_rate.md) for one adsorbed species.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isosteric_heat.html">
    <span class="label">Previous</span>
    <span class="title">isosteric_heat</span>
  </a>
  <a class="next-link" href="eley_rideal_rate.html">
    <span class="label">Next</span>
    <span class="title">eley_rideal_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
