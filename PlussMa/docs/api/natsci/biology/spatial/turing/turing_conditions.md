# `tur::turing_conditions`

[Back to Turing instability](../turing.md)

Whether diffusion destabilises a stable two-species steady state, and for which wavenumbers.

## Signature

```cpp
tur::Conditions tur::turing_conditions(
    const tur::Jacobian2& j,
    const pluss::Series& da,
    const pluss::Series& db);
```

## What It Does

A homogeneous steady state of a two-species reaction-diffusion system can be stable to uniform perturbations and yet unstable to spatial ones when the species diffuse at different rates: this is the Turing instability that makes patterns. With the Jacobian `J` of the reaction and diffusion coefficients `da`, `db`, a perturbation `exp(i k x)` grows according to the eigenvalues of `J - k^2 D`. The state is Turing unstable when

```{math}
f_u + g_v < 0, \qquad \det J > 0, \qquad d_a g_v + d_b f_u > 0, \qquad (d_a g_v + d_b f_u)^2 > 4 d_a d_b \det J.
```

The unstable wavenumbers then form the band `k^2` between the roots of `d_a d_b k^4 - (d_a g_v + d_b f_u) k^2 + \det J`. All entries and coefficients can carry lanes, so a sweep of parameters is one call.

`tur::Jacobian2` with fields `fu`, `fv`, `gu` and `gv`, each a `Series`: the entries of the Jacobian `J = [[fu, fv], [gu, gv]]` of the reaction at the homogeneous steady state, one value per lane.

`tur::Conditions` with fields:

| Field | Type | Meaning |
|---|---|---|
| `stable_without_diffusion` | `Series` bool | `fu + gv < 0` and `det J > 0`: the steady state is stable to uniform perturbations. |
| `turing_unstable` | `Series` bool | Stable without diffusion and unstable with it: all three conditions of Turing's analysis hold. |
| `k2_critical` | `Series` | `(da gv + db fu) / (2 da db)`, the squared wavenumber at which the instability sets in. |
| `k2_lower`, `k2_upper` | `Series` | The edges of the unstable band of squared wavenumbers; NaN where there is no band. |

## Parameters

`j`
: The Jacobian entries at the steady state, each a `Series` (any lane shape, broadcasting).

`da`, `db`
: The diffusion coefficients of the two species, positive.

## Returns

`tur::Conditions` with fields:

| Field | Type | Meaning |
|---|---|---|
| `stable_without_diffusion` | `Series` bool | `fu + gv < 0` and `det J > 0`: the steady state is stable to uniform perturbations. |
| `turing_unstable` | `Series` bool | Stable without diffusion and unstable with it: all three conditions of Turing's analysis hold. |
| `k2_critical` | `Series` | `(da gv + db fu) / (2 da db)`, the squared wavenumber at which the instability sets in. |
| `k2_lower`, `k2_upper` | `Series` | The edges of the unstable band of squared wavenumbers; NaN where there is no band. |

## Errors

None are raised.

## Practical Examples

### Example 1

The Jacobian `[[0.5, 1], [-1.5, -1]]` (a Brusselator at `a = 1`, `b = 1.5`) with diffusion `1` and `20`: stable without diffusion, Turing unstable, critical `k^2 = 9/40 = 0.225` and a band from 0.2 to 0.25.

<!-- example: natsci/reference/turing/turing_conditions_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto c = tur::turing_conditions(j, pluss::make_series({1.0}), pluss::make_series({20.0}));
  out.writeln("stable without diffusion =", c.stable_without_diffusion.to(pluss::ScalarType::Float64).items<double>(), " Turing unstable =", c.turing_unstable.to(pluss::ScalarType::Float64).items<double>());
  out.writeln("critical k^2 =", c.k2_critical.items<double>(), " band =", c.k2_lower.items<double>(), c.k2_upper.items<double>());
}
```

Output

```text
stable without diffusion = [1.0000]  Turing unstable = [1.0000]
critical k^2 = [0.2250]  band = [0.2000] [0.2500]
```
<!-- /example -->

### Example 2

Lanes: the ratio of diffusion coefficients decides. For `db = 1, 5, 20, 40` only the larger ratios give a band, which widens with `db`; where there is none the band is NaN.

<!-- example: natsci/reference/turing/turing_conditions_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto db = pluss::make_series({1.0, 5.0, 20.0, 40.0});
  const auto c = tur::turing_conditions(j, pluss::make_series({1.0}), db);
  out.writeln("db =", db.items<double>());
  out.writeln("Turing unstable =", c.turing_unstable.to(pluss::ScalarType::Float64).items<double>());
  out.writeln("band lower =", c.k2_lower.items<double>());
  out.writeln("band upper =", c.k2_upper.items<double>());
}
```

Output

```text
db = [1.0000, 5.0000, 20.0000, 40.0000]
Turing unstable = [0.0000, 0.0000, 1.0000, 1.0000]
band lower = [nan, nan, 0.2000, 0.0603]
band upper = [nan, nan, 0.2500, 0.4147]
```
<!-- /example -->

### Example 3

A state that is already unstable without diffusion (`b = 3` in the same Brusselator: `fu + gv = 1 > 0`) is not a Turing case: the first condition fails and no band is reported.

<!-- example: natsci/reference/turing/turing_conditions_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({2.0}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-3.0}), .gv = pluss::make_series({-1.0})};
  const auto c = tur::turing_conditions(j, pluss::make_series({1.0}), pluss::make_series({20.0}));
  out.writeln("stable without diffusion =", c.stable_without_diffusion.to(pluss::ScalarType::Float64).items<double>(), " Turing unstable =", c.turing_unstable.to(pluss::ScalarType::Float64).items<double>());
  out.writeln("band =", c.k2_lower.items<double>(), c.k2_upper.items<double>());
}
```

Output

```text
stable without diffusion = [0.0000]  Turing unstable = [0.0000]
band = [nan] [nan]
```
<!-- /example -->

## See Also

- [`tur::growth_rate`](growth_rate.md) gives the growth rate at each wavenumber.
- [`tur::unstable_modes`](unstable_modes.md) counts the unstable modes for any number of species.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="growth_rate.html">
    <span class="label">Next</span>
    <span class="title">growth_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
