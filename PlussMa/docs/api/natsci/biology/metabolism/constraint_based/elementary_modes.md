# `met::elementary_modes`

[Back to Constraint-based metabolism](../constraint_based.md)

The minimal steady-state flux patterns of a network.

## Signature

```cpp
pluss::Series met::elementary_modes(
    const met::Network& net,
    double tolerance = 1e-9,
    std::size_t max_modes = 2000000);
```

## What It Does

An elementary flux mode is a steady-state flux vector that uses a minimal set of reactions: none of its reactions can be removed without losing the steady state. Every steady-state flux is a non-negative combination of them. They are found by the double-description algorithm. A reversible reaction is split into a forward and a backward direction, and a mode that uses it appears once, with its natural sign. A reaction whose upper bound is not positive has no forward direction, and one whose lower bound is not negative has no backward direction. The number of modes grows quickly with network size.

## Parameters

`net`
: The network; its bounds must be vectors `[r]` and only their signs matter.

`tolerance`
: Values smaller than this count as zero.

`max_modes`
: The most intermediate modes allowed; the search stops with an error beyond it.

## Returns

A `Series` `[modes, r]`, each row scaled so that its largest absolute flux is 1.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the bounds are not vectors or the number of intermediate modes exceeds `max_modes`.

## Practical Examples

### Example 1

The two-route network has two modes, one through each route; every mode balances the metabolites.

<!-- example: natsci/reference/constraint_based/elementary_modes_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto m = met::elementary_modes(net);
  out.writeln("modes shape =", m.sizes());
  for (int i = 0; i < 2; ++i)
    out.writeln(m.select(0, i).items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("largest imbalance S v =", m.matmul(stoich.t()).abs().amax().item<double>());
}
```

Output

```text
modes shape = [2, 4]
[1.0000, 1.0000, 0.0000, 1.0000]
[1.0000, 0.0000, 1.0000, 1.0000]
largest imbalance S v = 0.0e+00
```
<!-- /example -->

### Example 2

A network with a reversible reaction. R2 interconverts A and B in both directions, R5 supplies B, R4 exports A. The mode that runs R2 backwards appears once, with a negative flux.

<!-- example: natsci/reference/constraint_based/elementary_modes_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // R1: -> A, R2: A <-> B, R3: B ->, R4: A ->, R5: -> B
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0, -1.0, 0.0,   0.0, 1.0, -1.0, 0.0, 1.0}).reshape({2, 5});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, -10.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 10.0, 10.0, 10.0, 10.0})};
  const auto m = met::elementary_modes(net);
  out.writeln("number of modes =", m.size(0));
  for (std::int64_t i = 0; i < m.size(0); ++i)
    out.writeln(m.select(0, i).items<double>());
}
```

Output

```text
number of modes = 4
[1.0000, 0.0000, 0.0000, 1.0000, 0.0000]
[0.0000, 0.0000, 1.0000, 0.0000, 1.0000]
[1.0000, 1.0000, 1.0000, 0.0000, 0.0000]
[0.0000, -1.0000, 0.0000, 1.0000, 1.0000]
```
<!-- /example -->

### Example 3

The bounds decide which modes exist: with R4 closed (bounds 0 to 0) the same network keeps only the modes that do not use it.

<!-- example: natsci/reference/constraint_based/elementary_modes_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0, -1.0, 0.0,   0.0, 1.0, -1.0, 0.0, 1.0}).reshape({2, 5});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, -10.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 10.0, 10.0, 0.0, 10.0})};
  const auto m = met::elementary_modes(net);
  out.writeln("number of modes =", m.size(0));
  for (std::int64_t i = 0; i < m.size(0); ++i)
    out.writeln(m.select(0, i).items<double>());
}
```

Output

```text
number of modes = 2
[0.0000, 0.0000, 1.0000, 0.0000, 1.0000]
[1.0000, 1.0000, 1.0000, 0.0000, 0.0000]
```
<!-- /example -->

### Example 4

A limit on the search: allowing only one intermediate mode stops the enumeration with an error.

<!-- example: natsci/reference/constraint_based/elementary_modes_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  try {
    met::elementary_modes(net, 1e-9, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: elementary_modes: intermediate mode count exceeded max_modes
```
<!-- /example -->

## See Also

- [`met::flux_balance`](flux_balance.md) optimises over the same set.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="single_knockouts.html">
    <span class="label">Previous</span>
    <span class="title">single_knockouts</span>
  </a>
  <a class="next-link" href="sample_fluxes.html">
    <span class="label">Next</span>
    <span class="title">sample_fluxes</span>
  </a>
</div>
<!-- apiref:nav:end -->
