# `tur::growth_rate`

[Back to Turing instability](../turing.md)

The growth rate of a perturbation of each wavenumber.

## Signature

```cpp
pluss::Series tur::growth_rate(
    const tur::Jacobian2& j,
    const pluss::Series& da,
    const pluss::Series& db,
    const pluss::Series& k2);
```

## What It Does

The largest real part of the two eigenvalues of `J - k^2 D`, the dispersion relation of the linearised system: positive means perturbations of that squared wavenumber `k2` grow. It is negative for every `k2` when the steady state is stable, and positive in the band `(k2_lower, k2_upper)` of [`tur::turing_conditions`](turing_conditions.md) when there is a Turing instability, with its maximum near the middle of the band.

## Parameters

`j`
: The Jacobian entries.

`da`, `db`
: Diffusion coefficients.

`k2`
: Squared wavenumbers, any shape that broadcasts with the others.

## Returns

A `Series` of growth rates, shaped by broadcasting.

## Errors

None are raised.

## Practical Examples

### Example 1

The dispersion relation of the Turing case: decay at `k2 = 0` (the real part is `(fu + gv) / 2 = -0.25`), growth inside the band 0.2 to 0.25, decay beyond.

<!-- example: natsci/reference/turing/growth_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto k2 = pluss::make_series({0.0, 0.1, 0.2, 0.225, 0.25, 0.3, 1.0});
  out.writeln("k^2    =", k2.items<double>());
  out.writeln("growth =", tur::growth_rate(j, pluss::make_series({1.0}), pluss::make_series({20.0}), k2).items<double>());
}
```

Output

```text
k^2    = [0.0000, 0.1000, 0.2000, 0.2250, 0.2500, 0.3000, 1.0000]
growth = [-0.2500, -0.1210, 0.0000, 0.0024, 0.0000, -0.0147, -0.5734]
```
<!-- /example -->

### Example 2

The band edges are the zeros: the growth rate at `k2 = 0.2` and `k2 = 0.25` is zero to rounding.

<!-- example: natsci/reference/turing/growth_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(1));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  out.writeln("growth at the edges =", tur::growth_rate(j, pluss::make_series({1.0}), pluss::make_series({20.0}), pluss::make_series({0.2, 0.25})).items<double>());
}
```

Output

```text
growth at the edges = [0.0e+00, 0.0e+00]
```
<!-- /example -->

### Example 3

Lanes: the largest growth rate over a grid of `k2` for four diffusion ratios, `[4, 1]` against `[200]` giving `[4, 200]`. It is negative for `db = 1` and `5` and positive, and rising, for 20 and 40.

<!-- example: natsci/reference/turing/growth_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto db = pluss::make_series({1.0, 5.0, 20.0, 40.0}).unsqueeze(-1);
  const auto k2 = pluss::series::arange(0, 200, 1, pluss::ScalarType::Float64).mul(0.005).unsqueeze(0);
  const auto g = tur::growth_rate(j, pluss::make_series({1.0}), db, k2);
  out.writeln("shape =", g.sizes());
  out.writeln("largest growth rate =", g.amax(-1, false).items<double>());
}
```

Output

```text
shape = [4, 200]
largest growth rate = [-0.2500, -0.2500, 0.0024, 0.1412]
```
<!-- /example -->

## See Also

- [`tur::turing_conditions`](turing_conditions.md) gives the band in closed form.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="turing_conditions.html">
    <span class="label">Previous</span>
    <span class="title">turing_conditions</span>
  </a>
  <a class="next-link" href="unstable_modes.html">
    <span class="label">Next</span>
    <span class="title">unstable_modes</span>
  </a>
</div>
<!-- apiref:nav:end -->
