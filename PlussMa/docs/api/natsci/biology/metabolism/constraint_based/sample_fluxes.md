# `met::sample_fluxes`

[Back to Constraint-based metabolism](../constraint_based.md)

Uniform samples of the flux vectors a network allows.

## Signature

```cpp
met::Sample met::sample_fluxes(
    const met::Network& net,
    std::int64_t chains,
    std::int64_t samples,
    std::int64_t thinning = 10,
    std::uint64_t seed = 0,
    const met::SamplingOptions& options = {});
```

## What It Does

Draws samples that are uniform on the set of fluxes satisfying `S v = 0` and the bounds, by hit-and-run: from the current point it picks a random direction in the nullspace of the balances, finds the segment that stays within the bounds and steps to a uniform point on it. `chains` independent chains advance together as lanes, starting from the Chebyshev centre, the point with the largest smallest margin to a bound. Reactions that the network pins to one value are found and held exactly. Where a bound is infinite, the sampled set is truncated at `bound_cap`.

`met::Sample` with fields:

| Field | Type | Meaning |
|---|---|---|
| `fluxes` | `Series` `[chains, samples, r]` | The samples. |
| `chebyshev_centre` | `Series` `[r]` | The starting point. |
| `chebyshev_radius` | `double` | The smallest margin to a bound at that point. |
| `fixed_reactions` | `std::vector<std::int64_t>` | Reactions held at a single value. |
| `truncated_bounds` | `std::int64_t` | The number of unbounded sides replaced by `bound_cap`. |

`met::SamplingOptions` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `bound_cap` | `double` | 1000 | Unbounded sides are truncated to plus or minus this; lower it when the true range is small. |
| `infinity_threshold` | `double` | 1e20 | A bound at least this large counts as unbounded, so sentinel values such as 1e300 are truncated too. |
| `fixed_range_tolerance` | `double` | 1e-9 | A reaction whose range is narrower than this is held at its value. |

## Parameters

`net`
: The network; its bounds must be vectors `[r]`.

`chains`
: Number of independent chains run together.

`samples`
: Samples kept per chain.

`thinning`
: Steps between kept samples; larger values make the kept samples less correlated.

`seed`
: Seed of the random numbers; the same seed gives the same samples. 0 takes the next seed of the library.

`options`
: See the table above.

## Returns

`met::Sample`, see the fields above.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `chains`, `samples` or `thinning` is not positive, the bounds are not vectors, the network is infeasible, or the feasible set is a single point.

## Practical Examples

### Example 1

Four chains of 500 samples of the two-route network. Every sample balances the metabolites and respects the bounds, and the mean uptake is close to the mean of the uniform set, `194.67 / 34 = 5.7255`, within the sampling error.

<!-- example: natsci/reference/constraint_based/sample_fluxes_1.cpp -->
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
  const auto s = met::sample_fluxes(net, 4, 500, 10, 7);
  out.writeln("samples shape =", s.fluxes.sizes());
  out.writeln("mean flux =", s.fluxes.mean(1, false).mean(0, false).items<double>());
  out.writeln("closed mean uptake =", 194.6666666667 / 34.0);
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("largest imbalance =", s.fluxes.matmul(stoich.t()).abs().amax().item<double>());
}
```

Output

```text
samples shape = [4, 500, 4]
mean flux = [5.7682, 2.9179, 2.8503, 5.7682]
closed mean uptake = 5.7255
largest imbalance = 8.5e-14
```
<!-- /example -->

### Example 2

The same seed gives the same samples, and a different seed does not. The Chebyshev centre and its margin describe where the chains start.

<!-- example: natsci/reference/constraint_based/sample_fluxes_2.cpp -->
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
  const auto a = met::sample_fluxes(net, 2, 50, 10, 3), b = met::sample_fluxes(net, 2, 50, 10, 3), c = met::sample_fluxes(net, 2, 50, 10, 4);
  out.writeln("same seed, largest difference =", a.fluxes.sub(b.fluxes).abs().amax().item<double>());
  out.writeln("other seed, largest difference =", a.fluxes.sub(c.fluxes).abs().amax().item<double>());
  out.writeln("Chebyshev centre =", a.chebyshev_centre.items<double>(), " margin =", a.chebyshev_radius);
}
```

Output

```text
same seed, largest difference = 0.0000
other seed, largest difference = 8.3779
Chebyshev centre = [6.0000, 3.0000, 3.0000, 6.0000]  margin = 3.0000
```
<!-- /example -->

### Example 3

Pinned reactions and unbounded sides: R2 is fixed at 3 by its bounds, and the export has no upper bound. The pinned reaction is reported, the truncated side is counted, and R2 equals 3 in every sample.

<!-- example: natsci/reference/constraint_based/sample_fluxes_3.cpp -->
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
  const met::Network pinned{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 3.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 3.0, 6.0, 1e300})};
  met::SamplingOptions options;
  options.bound_cap = 50.0;
  const auto s = met::sample_fluxes(pinned, 2, 200, 10, 5, options);
  out.writeln("fixed reaction =", s.fixed_reactions[0], " truncated sides =", s.truncated_bounds);
  out.writeln("R2 over all samples: smallest =", s.fluxes.select(2, 1).amin().item<double>(), " largest =", s.fluxes.select(2, 1).amax().item<double>());
}
```

Output

```text
fixed reaction = 1  truncated sides = 1
R2 over all samples: smallest = 3.0000  largest = 3.0000
```
<!-- /example -->

### Example 4

A request for no samples is rejected.

<!-- example: natsci/reference/constraint_based/sample_fluxes_4.cpp -->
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
    met::sample_fluxes(net, 2, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: sample_fluxes: bounds must be [r]; chains, samples, thinning positive
```
<!-- /example -->

## See Also

- [`met::flux_variability`](flux_variability.md) gives the ranges of the fluxes without sampling.
- [`met::elementary_modes`](elementary_modes.md) describes the same set by its extreme patterns.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="elementary_modes.html">
    <span class="label">Previous</span>
    <span class="title">elementary_modes</span>
  </a>
</div>
<!-- apiref:nav:end -->
