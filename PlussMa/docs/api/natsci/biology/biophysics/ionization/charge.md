# `ion::charge`

[Back to Ionization](../ionization.md)

The net charge of ionizable groups as a function of pH.

## Signature

```cpp
pluss::Series ion::charge(
    const pluss::Series& counts,
    const pluss::Series& pka,
    const pluss::Series& sign,
    const pluss::Series& ph);
```

## What It Does

Each group is an independent acid or base. A base of pK `p` is charged +1 when protonated, which has the fraction `1 / (1 + 10^(pH - p))`; an acid is charged -1 when deprotonated, `1 / (1 + 10^(p - pH))`. The net charge is the sum over groups, weighted by how many of each there are:

```{math}
Q(\mathrm{pH}) = \sum_g \frac{n_g s_g}{1 + 10^{s_g (\mathrm{pH} - \mathrm{p}K_g)}}.
```

It falls steadily as the pH rises, from the number of bases down to minus the number of acids. Use [`ion::protein_groups`](protein_groups.md) to build the groups of a protein sequence.

## Parameters

`counts`
: Number of groups of each type `[..., G]` (lanes, then groups).

`pka`
: The pK of each group `[..., G]` or `[G]`.

`sign`
: +1 for a base (charged when protonated, carries +1), -1 for an acid (charged when deprotonated, carries -1) `[G]`.

`ph`
: pH `[...]`; any shape that matches the lanes of `counts`, or a sweep of values with a single molecule.

## Returns

A `Series` `[...]` of net charges in units of the elementary charge.

## Errors

None are raised.

## Practical Examples

### Example 1

An amine and a carboxyl, as in an amino acid: +1 at low pH, 0 at the isoelectric point 5.95, -1 at high pH, against the closed form.

<!-- example: natsci/reference/ionization/charge_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // an amino-acid-like molecule: an amine of pK 9.6 (a base) and a carboxyl of pK 2.3 (an acid)
  const auto counts = pluss::make_series({1.0, 1.0}), pka = pluss::make_series({9.6, 2.3}), sign = pluss::make_series({1.0, -1.0});
  const auto ph = pluss::make_series({1.0, 2.3, 4.0, 5.95, 8.0, 9.6, 12.0});
  out.writeln("pH     =", ph.items<double>());
  out.writeln("charge =", ion::charge(counts, pka, sign, ph).items<double>());
  const auto base = ph.sub(9.6).mul(std::log(10.0)).exp().add(1.0).reciprocal();
  const auto acid = ph.neg().add(2.3).mul(std::log(10.0)).exp().add(1.0).reciprocal();
  out.writeln("closed =", base.sub(acid).items<double>());
}
```

Output

```text
pH     = [1.0000, 2.3000, 4.0000, 5.9500, 8.0000, 9.6000, 12.0000]
charge = [0.9523, 0.5000, 0.0196, 0.0000, -0.0245, -0.5000, -0.9960]
closed = [0.9523, 0.5000, 0.0196, 0.0000, -0.0245, -0.5000, -0.9960]
```
<!-- /example -->

### Example 2

Lanes: three peptides, one molecule per lane, each at its own pH. Counts and pK values are `[3, 9]`, the pH `[3]`.

<!-- example: natsci/reference/ionization/charge_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"GGKGG", "GGDGEG", "GHHHG"});
  const auto ph = pluss::make_series({7.0, 7.0, 7.0});
  out.writeln("charge at pH 7 =", ion::charge(g.counts, g.pka, g.sign, ph).items<double>());
}
```

Output

```text
charge at pH 7 = [0.759, -2.236, 0.022]
```
<!-- /example -->

### Example 3

The titration curve of one peptide: one molecule at nine pH values. Counts `[9]`, pH `[9]`; the charge decreases monotonically.

<!-- example: natsci/reference/ionization/charge_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"MKVHEDKRCY"});
  const auto ph = pluss::series::arange(2, 14, 1, pluss::ScalarType::Float64);
  out.writeln("pH     =", ph.items<double>());
  out.writeln("charge =", ion::charge(g.counts.select(0, 0), g.pka.select(0, 0), g.sign, ph).items<double>());
}
```

Output

```text
pH     = [2.000, 3.000, 4.000, 5.000, 6.000, 7.000, 8.000, 9.000, 10.000, 11.000, 12.000, 13.000]
charge = [4.960, 4.663, 3.517, 2.250, 1.438, 0.579, -0.020, -0.763, -2.418, -3.808, -4.469, -4.906]
```
<!-- /example -->

## See Also

- [`ion::isoelectric_point`](isoelectric_point.md) finds where it is zero.
- [`ion::buffer_capacity`](buffer_capacity.md) is its slope.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="buffer_capacity.html">
    <span class="label">Next</span>
    <span class="title">buffer_capacity</span>
  </a>
</div>
<!-- apiref:nav:end -->
