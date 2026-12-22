# `lk::log10_apparent_constant`

[Back to Proton linkage](../linkage.md)

The pH-dependent equilibrium constant of two states that differ in proton binding.

## Signature

```cpp
pluss::Series lk::log10_apparent_constant(
    const pluss::Series& log10_k_ref,
    const pluss::Series& ln_z_product_state,
    const pluss::Series& ln_z_start_state);
```

## What It Does

Two forms of a molecule, such as free and bound, native and unfolded, interconvert with an equilibrium constant `K_ref` that applies to the fully deprotonated forms. If the two forms bind protons differently, the constant seen at a given pH is

```{math}
\log_{10} K_{\mathrm{app}}(\mathrm{pH}) = \log_{10} K_{\mathrm{ref}} + \frac{\ln Z_{\mathrm{product}} - \ln Z_{\mathrm{start}}}{\ln 10},
```

and its slope is `d log10 K_app / d pH = <H>_start - <H>_product` (Wyman's linkage relation): a process that releases protons gets tighter as the pH rises, one that takes them up gets weaker. Pass the result to [`lk::bound_complex`](bound_complex.md) as an association constant.

## Parameters

`log10_k_ref`
: Base-10 logarithm of the constant of the deprotonated forms.

`ln_z_product_state`, `ln_z_start_state`
: `ln Z` of the two forms at the same pHs, from [`lk::ln_partition_independent`](ln_partition_independent.md) or [`lk::ln_partition_polyprotic`](ln_partition_polyprotic.md).

## Returns

A `Series` like the partition functions.

## Errors

None are raised.

## Practical Examples

### Example 1

A binding that releases a proton: a site of pK 7 on the free receptor falls to pK 4 in the complex. The constant is `K_ref` at high pH, a thousand times weaker at low pH, and changes around pH 4 to 7.

<!-- example: natsci/reference/linkage/log10_apparent_constant_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto one = pluss::make_series({1.0});
  const auto ph = pluss::make_series({2.0, 4.0, 5.5, 7.0, 9.0, 11.0});
  const auto free_state = lk::ln_partition_independent(one, pluss::make_series({7.0}), ph);
  const auto complex_state = lk::ln_partition_independent(one, pluss::make_series({4.0}), ph);
  out.writeln("pH            =", ph.items<double>());
  out.writeln("log10 K_app   =", lk::log10_apparent_constant(pluss::make_series({8.0}), complex_state, free_state).items<double>());
}
```

Output

```text
pH            = [2.0000, 4.0000, 5.5000, 7.0000, 9.0000, 11.0000]
log10 K_app   = [5.0043, 5.3006, 6.5000, 7.6994, 7.9957, 8.0000]
```
<!-- /example -->

### Example 2

The slope against pH is the proton difference: a central difference of `log10 K_app` equals the protonated fraction of the free site minus that of the complex site.

<!-- example: natsci/reference/linkage/log10_apparent_constant_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto one = pluss::make_series({1.0}), ref = pluss::make_series({8.0});
  const auto ph = pluss::make_series({3.0, 5.0, 6.0, 8.0});
  const double h = 1e-5;
  const auto k = [&](const pluss::Series &p) {
    return lk::log10_apparent_constant(ref, lk::ln_partition_independent(one, pluss::make_series({4.0}), p), lk::ln_partition_independent(one, pluss::make_series({7.0}), p));
  };
  out.writeln("slope     =", k(ph.add(h)).sub(k(ph.sub(h))).div(2.0 * h).items<double>());
  const auto f = [&](double p) { return ph.neg().add(p).mul(std::log(10.0)).neg().exp().add(1.0).reciprocal(); };
  out.writeln("<H> start - <H> product =", f(7.0).sub(f(4.0)).items<double>());
}
```

Output

```text
slope     = [0.090809, 0.899190, 0.899190, 0.090809]
<H> start - <H> product = [0.090809, 0.899190, 0.899190, 0.090809]
```
<!-- /example -->

### Example 3

No linkage: when the two forms have the same sites, the constant is the same at every pH.

<!-- example: natsci/reference/linkage/log10_apparent_constant_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(1));
  const auto counts = pluss::make_series({1.0, 2.0}), pka = pluss::make_series({6.0, 9.0});
  const auto ph = pluss::series::arange(1, 14, 1, pluss::ScalarType::Float64);
  const auto z = lk::ln_partition_independent(counts, pka, ph);
  const auto k = lk::log10_apparent_constant(pluss::make_series({5.0}), z, z);
  out.writeln("largest deviation from log10 K_ref =", k.sub(5.0).abs().amax().item<double>());
}
```

Output

```text
largest deviation from log10 K_ref = 0.0e+00
```
<!-- /example -->

## See Also

- [`lk::bound_complex`](bound_complex.md) uses it as the association constant.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ln_partition_polyprotic.html">
    <span class="label">Previous</span>
    <span class="title">ln_partition_polyprotic</span>
  </a>
  <a class="next-link" href="bound_complex.html">
    <span class="label">Next</span>
    <span class="title">bound_complex</span>
  </a>
</div>
<!-- apiref:nav:end -->
