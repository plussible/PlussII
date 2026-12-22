# `tur::unstable_modes`

[Back to Turing instability](../turing.md)

The number of growing modes of a reaction-diffusion system with any number of species.

## Signature

```cpp
pluss::Series tur::unstable_modes(
    const pluss::Series& jac,
    const pluss::Series& diffusion,
    const pluss::Series& k2);
```

## What It Does

For `S` species the matrix `J - k^2 D` has `S` eigenvalues, and the number with a positive real part is the number of growing modes at that wavenumber. A Turing instability is a wavenumber with at least one growing mode where there is none at `k2 = 0`. The count is found by the Routh-Hurwitz test, without computing eigenvalues.

## Parameters

`jac`
: The Jacobian `[..., S, S]`.

`diffusion`
: The diffusion coefficient of each species, `[S]` or `[..., S]`.

`k2`
: Squared wavenumbers `[...]`, one per lane of `jac`.

## Returns

A `Series` `[...]` of counts of eigenvalues with a positive real part.

## Errors

None are raised.

## Practical Examples

### Example 1

The two-species case as a check: counts of growing modes over `k2`, for the Jacobian `[[0.5, 1], [-1.5, -1]]` and `D = (1, 20)`: one inside the band 0.2 to 0.25 and none elsewhere.

<!-- example: natsci/reference/turing/unstable_modes_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto jac = pluss::make_series({0.5, 1.0,   -1.5, -1.0}).reshape({2, 2});
  const auto k2 = pluss::make_series({0.0, 0.1, 0.19, 0.21, 0.225, 0.24, 0.3, 1.0});
  out.writeln("k^2   =", k2.items<double>());
  out.print_defaults(PrintOptions{}.fixed(0));
  out.writeln("modes =", tur::unstable_modes(jac, pluss::make_series({1.0, 20.0}), k2).items<double>());
}
```

Output

```text
k^2   = [0.000, 0.100, 0.190, 0.210, 0.225, 0.240, 0.300, 1.000]
modes = [0, 0, 0, 1, 1, 1, 0, 0]
```
<!-- /example -->

### Example 2

Three species: the two-species block of the first case plus a third species that grows at rate 0.3 and diffuses at 0.5, so it is unstable for `k2 < 0.6`. The counts add: 1 from the third species at small `k2`, 2 inside the band, 0 beyond `k2 = 0.6`.

<!-- example: natsci/reference/turing/unstable_modes_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto jac = pluss::make_series({0.5, 1.0, 0.0,   -1.5, -1.0, 0.0,   0.0, 0.0, 0.3}).reshape({3, 3});
  const auto k2 = pluss::make_series({0.0, 0.1, 0.225, 0.4, 0.7, 2.0});
  out.writeln("k^2   =", k2.items<double>());
  out.print_defaults(PrintOptions{}.fixed(0));
  out.writeln("modes =", tur::unstable_modes(jac, pluss::make_series({1.0, 20.0, 0.5}), k2).items<double>());
}
```

Output

```text
k^2   = [0.000, 0.100, 0.225, 0.400, 0.700, 2.000]
modes = [1, 1, 2, 1, 0, 0]
```
<!-- /example -->

### Example 3

Lanes: diffusion coefficients per lane, `[4, 2]`, at the critical wavenumber `k2 = 0.225` of each. Only `db = 20` and `40` have a growing mode there.

<!-- example: natsci/reference/turing/unstable_modes_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto jac = pluss::make_series({0.5, 1.0,   -1.5, -1.0}).reshape({2, 2}).unsqueeze(0).expand({4, 2, 2}).contiguous();
  const auto diffusion = pluss::make_series({1.0, 1.0,   1.0, 5.0,   1.0, 20.0,   1.0, 40.0}).reshape({4, 2});
  const auto k2 = pluss::make_series({0.225, 0.225, 0.225, 0.225});
  out.writeln("db    =", diffusion.select(1, 1).items<double>());
  out.writeln("modes =", tur::unstable_modes(jac, diffusion, k2).items<double>());
}
```

Output

```text
db    = [1, 5, 20, 40]
modes = [0, 0, 1, 1]
```
<!-- /example -->

## See Also

- [`tur::turing_conditions`](turing_conditions.md) and [`tur::growth_rate`](growth_rate.md) are the two-species forms.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="growth_rate.html">
    <span class="label">Previous</span>
    <span class="title">growth_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
