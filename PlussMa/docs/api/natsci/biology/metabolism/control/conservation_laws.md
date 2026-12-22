# `ctl::conservation_laws`

[Back to Metabolic control analysis](../control.md)

The conserved moieties of a reaction network.

## Signature

```cpp
pluss::Series ctl::conservation_laws(
    const pluss::Series& stoichiometry,
    double tolerance = 1e-10);
```

## What It Does

When metabolites are linked by conservation, such as the sum of ATP, ADP and AMP, the rows of the stoichiometry matrix are not independent and the steady-state concentrations are not unique without the totals. The conservation matrix `Gamma` has orthonormal rows that span the left null space of `N`, so `Gamma N = 0`: each row is a combination of concentrations that no reaction changes. It is returned with as many rows as there are laws, none when there are none. Rows are determined up to sign.

## Parameters

`stoichiometry`
: The matrix `N` `[S, R]`, rows are metabolites.

`tolerance`
: Singular values below this fraction of the largest count as zero.

## Returns

A `Series` `[C, S]` of `C` conservation laws, with `C = 0` when there are none.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the stoichiometry is not a matrix.

## Practical Examples

### Example 1

A chain of three metabolites `A <-> B <-> C` conserves the total `A + B + C`: one law with equal weights `1 / sqrt(3)`.

<!-- example: natsci/reference/control/conservation_laws_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const auto g = ctl::conservation_laws(stoich);
  out.writeln("shape =", g.sizes(), " |law| =", g.abs().reshape({3}).items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("Gamma N =", g.matmul(stoich).abs().amax().item<double>());
}
```

Output

```text
shape = [1, 3]  |law| = [0.57735, 0.57735, 0.57735]
Gamma N = 2.2e-16
```
<!-- /example -->

### Example 2

An open pathway has no conservation: the matrix has no rows.

<!-- example: natsci/reference/control/conservation_laws_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  out.writeln("shape of the conservation matrix =", ctl::conservation_laws(stoich).sizes());
}
```

Output

```text
shape of the conservation matrix = [0, 2]
```
<!-- /example -->

### Example 3

Two independent cycles, `A <-> B` and `C <-> D`, give two laws: orthonormal rows that annihilate the stoichiometry.

<!-- example: natsci/reference/control/conservation_laws_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(1));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, 0.0,   0.0, -1.0,   0.0, 1.0}).reshape({4, 2});
  const auto g = ctl::conservation_laws(stoich);
  out.writeln("shape =", g.sizes());
  out.writeln("Gamma N =", g.matmul(stoich).abs().amax().item<double>());
  out.writeln("Gamma Gamma^T - I =", g.matmul(g.t()).sub(pluss::series::eye(2, pluss::Config{}.with_dtype(pluss::ScalarType::Float64))).abs().amax().item<double>());
}
```

Output

```text
shape = [2, 4]
Gamma N = 2.2e-16
Gamma Gamma^T - I = 1.1e-16
```
<!-- /example -->

## See Also

- [`ctl::coefficients`](coefficients.md) and [`ctl::steady_state`](steady_state.md) take the matrix for systems with conservation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="elasticities.html">
    <span class="label">Previous</span>
    <span class="title">elasticities</span>
  </a>
  <a class="next-link" href="coefficients.html">
    <span class="label">Next</span>
    <span class="title">coefficients</span>
  </a>
</div>
<!-- apiref:nav:end -->
