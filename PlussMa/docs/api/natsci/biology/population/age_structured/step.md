# `age::step`

[Back to Age-structured populations](../age_structured.md)

Advance an age-structured population by one time step of the grid.

## Signature

```cpp
pluss::Series age::step(
    const pluss::Series& n,
    const age::Model& model,
    const age::Grid& grid);
```

## What It Does

Advances the McKendrick-von Foerster equation `dn/dt + dn/da = -mu(a, N) n`, with births `n(0, t) = B(t)` entering at age 0, by one step of length `h = grid.step`. On the diagonal grid the transport is an exact shift of one node, mortality is integrated exactly along each characteristic, and the newborn node is solved implicitly from the birth integral, so the scheme is second order, has no numerical diffusion and no step-size limit. Survivors of the last node stay in it as a plus group. For density-dependent rates the step evaluates the rates twice, as a predictor and a corrector.

`age::Grid` with fields:

| Field | Type | Default | Effect |
|---|---|---|---|
| `step` | `double` | 0.1 | Age spacing and time step `h`. Smaller steps are more accurate (second order) and need more nodes for the same age range. |
| `nodes` | `std::int64_t` | 200 | Number of age nodes `a_j = j h`, `j = 0..nodes - 1`. The last node is a plus group that collects survivors. |

The grid also gives `ages()`, the node ages `[nodes]` (Float64 unless a configuration is passed), and `maximum_age()`, `step * (nodes - 1)`.

`age::Model` with fields:

| Field | Type | Default | Effect |
|---|---|---|---|
| `mortality` | callable `(ages, total) -> Series` | none | Mortality rate `mu(a, N)` at each age node, shaped `[..., A]` or `[A]`. `ages` is the node ages `[A]` and `total` the population total `[...]`. |
| `fecundity` | callable `(ages, total) -> Series` | none | Fecundity `beta(a, N)`, same form. |
| `density_dependent` | `bool` | false | Set to true when either callable reads `total`; each step then evaluates the rates twice, as a predictor and a corrector. Leave false otherwise to save the second evaluation. |

## Parameters

`n`
: Age density `[..., A]` with `A = grid.nodes`; leading axes are lanes.

`model`
: The mortality and fecundity callables and the `density_dependent` switch, see above.

`grid`
: The age grid, see above.

## Returns

A `Series` shaped like `n`: the density one step later.

## Errors

None are raised by `step` itself; the model callables must return values broadcastable to `[..., A]`.

## Practical Examples

### Example 1

One step from the stable age density: with constant rates the whole density grows by `exp(r h)`, `r = beta - mu = 0.3`.

<!-- example: natsci/reference/age_structured/step_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto n0 = ages.mul(-0.5).exp();  // the stable age density for r = 0.3, mu = 0.2
  const auto n1 = age::step(n0, model, grid);
  out.writeln("total ratio =", age::total(n1, grid).div(age::total(n0, grid)).item<double>(), " exp(r h) =", std::exp(0.3 * grid.step));
  out.writeln("newborn node =", n1.select(0, 0).item<double>(), " previous =", n0.select(0, 0).item<double>());
}
```

Output

```text
total ratio = 1.030460  exp(r h) = 1.030455
newborn node = 1.030625  previous = 1.000000
```
<!-- /example -->

### Example 2

The plus group: with a coarse grid of 5 nodes the oldest node accumulates the survivors instead of losing them.

<!-- example: natsci/reference/age_structured/step_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 1.0, .nodes = 5};
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.1); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  auto n = pluss::make_series({0.0, 0.0, 0.0, 0.0, 1.0});
  for (int i = 0; i < 3; ++i) {
    n = age::step(n, model, grid);
    out.writeln("step", i + 1, " last node =", n.select(0, 4).item<double>(), " exact", std::exp(-0.1 * (i + 1)));
  }
}
```

Output

```text
step 1  last node = 0.904837  exact 0.904837
step 2  last node = 0.818731  exact 0.818731
step 3  last node = 0.740818  exact 0.740818
```
<!-- /example -->

### Example 3

Density dependence: mortality `0.2 + 0.1 N` read from the total, so the model is marked `density_dependent` and the step uses the predictor-corrector.

<!-- example: natsci/reference/age_structured/step_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &total) { return a.mul(0.0).add(total.unsqueeze(-1).mul(0.1).add(0.2)); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity, .density_dependent = true};
  const auto n0 = ages.mul(-0.5).exp();
  const auto n1 = age::step(n0, model, grid);
  out.writeln("total before =", age::total(n0, grid).item<double>(), " after =", age::total(n1, grid).item<double>());
}
```

Output

```text
total before = 2.000321  after = 2.020226
```
<!-- /example -->

## See Also

- [`age::simulate`](simulate.md) repeats the step.
- [`age::trajectory`](trajectory.md) keeps every step.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="survivorship.html">
    <span class="label">Previous</span>
    <span class="title">survivorship</span>
  </a>
  <a class="next-link" href="simulate.html">
    <span class="label">Next</span>
    <span class="title">simulate</span>
  </a>
</div>
<!-- apiref:nav:end -->
