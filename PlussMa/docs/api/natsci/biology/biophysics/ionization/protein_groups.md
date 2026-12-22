# `ion::protein_groups`

[Back to Ionization](../ionization.md)

The ionizable groups of protein sequences.

## Signature

```cpp
ion::Groups ion::protein_groups(
    const std::vector<std::string>& sequences);
```

## What It Does

Builds the group tables for [`ion::charge`](charge.md), [`ion::buffer_capacity`](buffer_capacity.md) and [`ion::isoelectric_point`](isoelectric_point.md) from one-letter amino-acid sequences, one row per sequence. Each sequence has an N terminus and a C terminus, whose pK depends on the first and last residue, and counts of the ionizable side chains. Side-chain pK values: K 10.0, R 12.0, H 5.98 (bases) and D 4.05, E 4.45, C 9.0, Y 10.0 (acids). Termini: N 7.5 and C 3.55, with the pK of the N terminus 7.59 for A, 7.0 for M, 6.93 for S, 8.36 for P, 6.82 for T, 7.44 for V and 7.7 for E, and of the C terminus 4.55 for D and 4.75 for E. Case is ignored.

`ion::Groups` with fields:

| Field | Type | Meaning |
|---|---|---|
| `counts` | `Series` `[N, 9]` | Number of groups of each type in each sequence. |
| `pka` | `Series` `[N, 9]` | The pK of each group type; the two termini depend on the first and last residue. |
| `sign` | `Series` `[9]` | +1 for a base (charged when protonated), -1 for an acid (charged when deprotonated). |

The nine group types are, in order, the N terminus, the C terminus and the side chains of K, R, H, D, E, C and Y.

## Parameters

`sequences`
: One-letter codes of the twenty amino acids, any case; each sequence at least one residue.

## Returns

`ion::Groups` with fields:

| Field | Type | Meaning |
|---|---|---|
| `counts` | `Series` `[N, 9]` | Number of groups of each type in each sequence. |
| `pka` | `Series` `[N, 9]` | The pK of each group type; the two termini depend on the first and last residue. |
| `sign` | `Series` `[9]` | +1 for a base (charged when protonated), -1 for an acid (charged when deprotonated). |

The nine group types are, in order, the N terminus, the C terminus and the side chains of K, R, H, D, E, C and Y.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when a sequence is empty or contains a letter that is not one of the twenty codes.

## Practical Examples

### Example 1

The groups of one sequence: counts of the nine types in the order N terminus, C terminus, K, R, H, D, E, C, Y, with their pK values.

<!-- example: natsci/reference/ionization/protein_groups_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto g = ion::protein_groups({"MKVHEDKRCY"});
  out.writeln("counts =", g.counts.select(0, 0).items<double>());
  out.writeln("pK     =", g.pka.select(0, 0).items<double>());
  out.writeln("sign   =", g.sign.items<double>());
}
```

Output

```text
counts = [1.00, 1.00, 2.00, 1.00, 1.00, 1.00, 1.00, 1.00, 1.00]
pK     = [7.00, 3.55, 10.00, 12.00, 5.98, 4.05, 4.45, 9.00, 10.00]
sign   = [1.00, -1.00, 1.00, 1.00, 1.00, -1.00, -1.00, -1.00, -1.00]
```
<!-- /example -->

### Example 2

The termini depend on the end residues: the N terminus pK of four sequences starting with A, M, P and G, and the C terminus pK of sequences ending in D, E and G.

<!-- example: natsci/reference/ionization/protein_groups_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto n = ion::protein_groups({"AGGG", "MGGG", "PGGG", "GGGG"});
  out.writeln("N terminus pK =", n.pka.select(1, 0).items<double>());
  const auto c = ion::protein_groups({"GGGD", "GGGE", "GGGG"});
  out.writeln("C terminus pK =", c.pka.select(1, 1).items<double>());
}
```

Output

```text
N terminus pK = [7.59, 7.00, 8.36, 7.50]
C terminus pK = [4.55, 4.75, 3.55]
```
<!-- /example -->

### Example 3

Case does not matter, and sequences can differ in length: counts of two sequences, one in lower case.

<!-- example: natsci/reference/ionization/protein_groups_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto g = ion::protein_groups({"kkrdecyh", "GGG"});
  out.writeln("shape =", g.counts.sizes());
  out.writeln("first  (N, C, K, R, H, D, E, C, Y) =", g.counts.select(0, 0).items<double>());
  out.writeln("second (N, C, K, R, H, D, E, C, Y) =", g.counts.select(0, 1).items<double>());
}
```

Output

```text
shape = [2, 9]
first  (N, C, K, R, H, D, E, C, Y) = [1, 1, 2, 1, 1, 1, 1, 1, 1]
second (N, C, K, R, H, D, E, C, Y) = [1, 1, 0, 0, 0, 0, 0, 0, 0]
```
<!-- /example -->

### Example 4

An empty sequence and an invalid letter are rejected.

<!-- example: natsci/reference/ionization/protein_groups_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  for (const std::string &s : {std::string(""), std::string("GGBG")}) {
    try {
      ion::protein_groups({s});
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  }
}
```

Output

```text
natsci: protein_groups: empty sequence
natsci: protein_groups: sequences use the twenty one-letter amino-acid codes (A C D E F G H I K L M N P Q R S T V W Y)
```
<!-- /example -->

## See Also

- [`ion::charge`](charge.md), [`ion::buffer_capacity`](buffer_capacity.md) and [`ion::isoelectric_point`](isoelectric_point.md) take the tables.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isoelectric_point.html">
    <span class="label">Previous</span>
    <span class="title">isoelectric_point</span>
  </a>
</div>
<!-- apiref:nav:end -->
