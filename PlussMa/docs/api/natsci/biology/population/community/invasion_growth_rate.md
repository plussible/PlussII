# `com::invasion_growth_rate`

[Back to Community ecology](../community.md)

The growth rate of a species at low density in a Lotka-Volterra community.

## Signature

```cpp
pluss::Series com::invasion_growth_rate(
    const pluss::Series& r,
    const pluss::Series& a,
    const pluss::Series& resident);
```

## What It Does

In the Lotka-Volterra model `dn_i/dt = n_i (r_i + sum_j A_ij n_j)`, the resident species settle at the equilibrium `n*` that solves `A_RR n_R = -r_R` on the resident subset. The invasion growth rate of species `i` is then `r_i + sum_j A_ij n*_j`, the per-capita rate at which `i` would grow when rare. A positive rate means the species can enter; the residents themselves have rate 0. Use it to test coexistence and to tell which species a community can resist.

## Parameters

`r`
: Intrinsic growth rates `[..., S]`.

`a`
: Interaction matrix `[..., S, S]`; negative entries are competition.

`resident`
: Mask `[S]`, 1 for species in the resident community and 0 for the others. Adding a species to the resident set changes the equilibrium everyone else sees.

## Returns

A `Series` `[..., S]` of growth rates at low density, 0 for the residents.

## Errors

A singular resident subsystem is reported by the linear solver as a `pluss::Error`.

## Practical Examples

### Example 1

Two competitors with equal growth rate 1 and competition coefficient 0.5: each can invade the other, since `1 - 0.5 = 0.5 > 0`.

<!-- example: natsci/reference/community/invasion_growth_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::make_series({1.0, 1.0});
  const auto a = pluss::make_series({-1.0, -0.5, -0.5, -1.0}).reshape({2, 2});
  out.writeln("species 1 resident:", com::invasion_growth_rate(r, a, pluss::make_series({1.0, 0.0})).items<double>());
  out.writeln("species 2 resident:", com::invasion_growth_rate(r, a, pluss::make_series({0.0, 1.0})).items<double>());
  out.writeln("both resident:     ", com::invasion_growth_rate(r, a, pluss::make_series({1.0, 1.0})).items<double>());
}
```

Output

```text
species 1 resident: [0.0000, 0.5000]
species 2 resident: [0.5000, 0.0000]
both resident:      [0.0000, 0.0000]
```
<!-- /example -->

### Example 2

Strong competition (coefficient 1.5) gives exclusion: the invader's rate is negative, `1 - 1.5 < 0`.

<!-- example: natsci/reference/community/invasion_growth_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::make_series({1.0, 1.0});
  const auto a = pluss::make_series({-1.0, -1.5, -1.5, -1.0}).reshape({2, 2});
  out.writeln("species 1 resident:", com::invasion_growth_rate(r, a, pluss::make_series({1.0, 0.0})).items<double>());
}
```

Output

```text
species 1 resident: [0.0000, -0.5000]
```
<!-- /example -->

### Example 3

Lanes: three competition strengths at once; the invasion rate falls through zero at coefficient 1.

<!-- example: natsci/reference/community/invasion_growth_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto strength = pluss::make_series({0.5, 1.0, 1.5});
  const auto r = pluss::make_series({1.0, 1.0});
  const auto off = strength.neg().unsqueeze(-1);
  const auto a = pluss::series::pile({pluss::series::unite({off.mul(0.0).sub(1.0), off}, -1), pluss::series::unite({off, off.mul(0.0).sub(1.0)}, -1)}, -2);
  out.writeln("shape =", a.sizes());
  out.writeln("invader's rate =", com::invasion_growth_rate(r, a, pluss::make_series({1.0, 0.0})).select(1, 1).items<double>());
}
```

Output

```text
shape = [3, 2, 2]
invader's rate = [0.5000, 0.0000, -0.5000]
```
<!-- /example -->

## See Also

- [`com::chemostat_rate`](chemostat_rate.md) is a resource-based alternative.
- [`com::spectral_abscissa`](spectral_abscissa.md) tests the resident equilibrium's stability.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="random_community.html">
    <span class="label">Previous</span>
    <span class="title">random_community</span>
  </a>
  <a class="next-link" href="chemostat_rate.html">
    <span class="label">Next</span>
    <span class="title">chemostat_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
