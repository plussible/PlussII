# `ion::buffer_capacity`

[Back to Ionization](../ionization.md)

The Van Slyke buffer capacity of ionizable groups.

## Signature

```cpp
pluss::Series ion::buffer_capacity(
    const pluss::Series& counts,
    const pluss::Series& pka,
    const pluss::Series& sign,
    const pluss::Series& ph);
```

## What It Does

How much the charge changes per unit of pH, per mole: the amount of acid or base the groups take up to move the pH by one unit. With the charged fraction `f` of each group,

```{math}
\beta(\mathrm{pH}) = \ln 10 \sum_g n_g f_g (1 - f_g).
```

Each group contributes a peak at its own pK, of height `ln 10 / 4 = 0.5756` per group, and almost nothing more than two units away.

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

A `Series` `[...]` of buffer capacities in mol per pH unit per mol.

## Errors

None are raised.

## Practical Examples

### Example 1

One group of pK 6: the capacity peaks at the pK with `ln 10 / 4`, and drops to 0.19 one unit away.

<!-- example: natsci/reference/ionization/buffer_capacity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto counts = pluss::make_series({1.0}), pka = pluss::make_series({6.0}), sign = pluss::make_series({1.0});
  const auto ph = pluss::make_series({4.0, 5.0, 6.0, 7.0, 8.0});
  out.writeln("pH   =", ph.items<double>());
  out.writeln("beta =", ion::buffer_capacity(counts, pka, sign, ph).items<double>());
  out.writeln("peak ln(10)/4 =", std::log(10.0) / 4.0);
}
```

Output

```text
pH   = [4.0000, 5.0000, 6.0000, 7.0000, 8.0000]
beta = [0.0226, 0.1903, 0.5756, 0.1903, 0.0226]
peak ln(10)/4 = 0.5756
```
<!-- /example -->

### Example 2

The capacity is proportional to the number of groups: three groups of the same pK buffer three times as much.

<!-- example: natsci/reference/ionization/buffer_capacity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto pka = pluss::make_series({6.0}), sign = pluss::make_series({-1.0});
  const auto ph = pluss::make_series({5.0, 6.0, 7.0});
  const auto one = ion::buffer_capacity(pluss::make_series({1.0}), pka, sign, ph);
  const auto three = ion::buffer_capacity(pluss::make_series({3.0}), pka, sign, ph);
  out.writeln("one group    =", one.items<double>());
  out.writeln("three groups =", three.items<double>(), " ratio =", three.div(one).items<double>());
}
```

Output

```text
one group    = [0.1903, 0.5756, 0.1903]
three groups = [0.5709, 1.7269, 0.5709]  ratio = [3.0000, 3.0000, 3.0000]
```
<!-- /example -->

### Example 3

A histidine-rich peptide buffers best near the histidine pK 5.98 and hardly at pH 3 or 9. Capacity at seven pH values.

<!-- example: natsci/reference/ionization/buffer_capacity_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"GHHHHHHHHG"});
  const auto ph = pluss::make_series({3.0, 4.5, 5.5, 6.0, 6.5, 7.5, 9.0});
  out.writeln("pH   =", ph.items<double>());
  out.writeln("beta =", ion::buffer_capacity(g.counts.select(0, 0), g.pka.select(0, 0), g.sign, ph).items<double>());
}
```

Output

```text
pH   = [3.000, 4.500, 5.500, 6.000, 6.500, 7.500, 9.000]
beta = [0.414, 0.783, 3.490, 4.679, 3.474, 1.100, 0.086]
```
<!-- /example -->

## See Also

- [`ion::charge`](charge.md) is the quantity it differentiates, in magnitude.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="charge.html">
    <span class="label">Previous</span>
    <span class="title">charge</span>
  </a>
  <a class="next-link" href="isoelectric_point.html">
    <span class="label">Next</span>
    <span class="title">isoelectric_point</span>
  </a>
</div>
<!-- apiref:nav:end -->
