# `ion::isoelectric_point`

[Back to Ionization](../ionization.md)

The pH at which ionizable groups carry no net charge.

## Signature

```cpp
pluss::Series ion::isoelectric_point(
    const pluss::Series& counts,
    const pluss::Series& pka,
    const pluss::Series& sign,
    double lo = -2.0,
    double hi = 16.0,
    int iterations = 60);
```

## What It Does

Solves `Q(pI) = 0` for every lane at once. The charge falls strictly with pH, so the root is unique; the function halves the interval `[lo, hi]` `iterations` times on all lanes together. For two groups, one acid and one base, it is the mean of their pK values; for a protein, the pH at which it does not move in an electric field.

## Parameters

`counts`, `pka`, `sign`
: As in [`ion::charge`](charge.md).

`lo`, `hi`
: The interval searched, in pH units; it must contain the root. Widen it for extreme molecules.

`iterations`
: Number of halvings; the answer is within `(hi - lo) / 2^iterations` of the root. 60 reaches machine precision; fewer is coarser.

## Returns

A `Series` `[...]` of pH values.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `lo >= hi` or `iterations` is not positive.

## Practical Examples

### Example 1

One acid and one base: the isoelectric point is the mean of the two pK values, `(9.6 + 2.3) / 2 = 5.95`.

<!-- example: natsci/reference/ionization/isoelectric_point_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // an amino-acid-like molecule: an amine of pK 9.6 (a base) and a carboxyl of pK 2.3 (an acid)
  const auto counts = pluss::make_series({1.0, 1.0}), pka = pluss::make_series({9.6, 2.3}), sign = pluss::make_series({1.0, -1.0});
  out.writeln("pI =", ion::isoelectric_point(counts, pka, sign).item<double>());
}
```

Output

```text
pI = 5.950000
```
<!-- /example -->

### Example 2

Lanes: the isoelectric point of four peptides, and the charge at the point found, which is zero to rounding.

<!-- example: natsci/reference/ionization/isoelectric_point_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto g = ion::protein_groups({"GGGG", "GKKKG", "GDEDEG", "GHCYG"});
  const auto pi = ion::isoelectric_point(g.counts, g.pka, g.sign);
  out.writeln("pI     =", pi.items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("charge =", ion::charge(g.counts, g.pka, g.sign, pi).items<double>());
}
```

Output

```text
pI     = [5.525, 10.302, 3.434, 6.731]
charge = [2.2e-16, -3.3e-16, -6.7e-16, -3.8e-16]
```
<!-- /example -->

### Example 3

Fewer iterations give a coarser answer: with 5 halvings of the default 18-unit interval the error is up to `18 / 32`.

<!-- example: natsci/reference/ionization/isoelectric_point_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // an amino-acid-like molecule: an amine of pK 9.6 (a base) and a carboxyl of pK 2.3 (an acid)
  const auto counts = pluss::make_series({1.0, 1.0}), pka = pluss::make_series({9.6, 2.3}), sign = pluss::make_series({1.0, -1.0});
  for (int n : {3, 5, 8, 12, 60})
    out.writeln("iterations =", n, " pI =", ion::isoelectric_point(counts, pka, sign, -2.0, 16.0, n).item<double>());
}
```

Output

```text
iterations = 3  pI = 5.87500
iterations = 5  pI = 6.15625
iterations = 8  pI = 5.98047
iterations = 12  pI = 5.95190
iterations = 60  pI = 5.95000
```
<!-- /example -->

### Example 4

An empty search interval is rejected.

<!-- example: natsci/reference/ionization/isoelectric_point_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // an amino-acid-like molecule: an amine of pK 9.6 (a base) and a carboxyl of pK 2.3 (an acid)
  const auto counts = pluss::make_series({1.0, 1.0}), pka = pluss::make_series({9.6, 2.3}), sign = pluss::make_series({1.0, -1.0});
  try {
    ion::isoelectric_point(counts, pka, sign, 8.0, 4.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: isoelectric_point: need lo < hi and a positive iteration count
```
<!-- /example -->

## See Also

- [`ion::charge`](charge.md) is the function whose root it finds.
- [`ion::protein_groups`](protein_groups.md) builds the groups of a sequence.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="buffer_capacity.html">
    <span class="label">Previous</span>
    <span class="title">buffer_capacity</span>
  </a>
  <a class="next-link" href="protein_groups.html">
    <span class="label">Next</span>
    <span class="title">protein_groups</span>
  </a>
</div>
<!-- apiref:nav:end -->
