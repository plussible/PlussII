# `age::simulate`

[Back to Age-structured populations](../age_structured.md)

Advance an age-structured population a number of steps.

## Signature

```cpp
pluss::Series age::simulate(
    const pluss::Series& n0,
    const age::Model& model,
    const age::Grid& grid,
    std::int64_t steps);
```

## What It Does

Applies [`age::step`](step.md) `steps` times, so the time advanced is `steps * grid.step`, and returns the final density. With constant rates it reproduces the continuous Euler-Lotka growth `r = beta - mu`; with density dependence it settles at the Gurtin-MacCamy equilibrium. For the whole path use [`age::trajectory`](trajectory.md).

## Parameters

`n0`
: Initial age density `[..., A]`; its last axis must equal `grid.nodes`.

`model`
: Mortality, fecundity and the `density_dependent` switch, see [`age::step`](step.md).

`grid`
: The age grid.

`steps`
: Number of steps, zero or more; zero returns `n0`.

## Returns

A `Series` shaped like `n0`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `steps` is negative or the last axis of `n0` is not `grid.nodes`.

## Practical Examples

### Example 1

Constant rates from the stable density: after 10 time units the total has grown by `exp(0.3 x 10)` to the accuracy of the truncated age range.

<!-- example: natsci/reference/age_structured/simulate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto n0 = ages.mul(-0.5).exp();  // the stable age density for r = 0.3, mu = 0.2
  const auto n = age::simulate(n0, model, grid, 100);
  out.writeln("growth of the total =", age::total(n, grid).div(age::total(n0, grid)).item<double>(), " exp(3) =", std::exp(3.0));
}
```

Output

```text
growth of the total = 20.10394  exp(3) = 20.08554
```
<!-- /example -->

### Example 2

Density dependence: with mortality `0.2 + 0.1 N` and fecundity 0.5 the total approaches the equilibrium `(0.5 - 0.2) / 0.1 = 3`.

<!-- example: natsci/reference/age_structured/simulate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &total) { return a.mul(0.0).add(total.unsqueeze(-1).mul(0.1).add(0.2)); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity, .density_dependent = true};
  const auto n0 = ages.neg().exp();
  for (int steps : {0, 50, 150, 400, 1000})
    out.writeln("t =", steps * grid.step, " total =", age::total(age::simulate(n0, model, grid, steps), grid).item<double>());
}
```

Output

```text
t = 0.0000  total = 1.0008
t = 5.0000  total = 2.0990
t = 15.0000  total = 2.9382
t = 40.0000  total = 3.0009
t = 100.0000  total = 3.0009
```
<!-- /example -->

### Example 3

Lanes: two initial densities simulated together, a population started at the stable density and one started with only newborns.

<!-- example: natsci/reference/age_structured/simulate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto stable = ages.mul(-0.5).exp();
  const auto newborns = ages.lt(1.0).to(pluss::ScalarType::Float64);
  const auto n0 = pluss::series::pile({stable, newborns.mul(age::total(stable, grid).item<double>() / age::total(newborns, grid).item<double>())}, 0);
  const auto n = age::simulate(n0, model, grid, 200);
  out.writeln("totals at t = 20 =", age::total(n, grid).items<double>());
  out.writeln("growth rates r over the last unit =", age::total(age::simulate(n, model, grid, 10), grid).div(age::total(n, grid)).log().items<double>());
}
```

Output

```text
totals at t = 20 = [808.4699, 830.4433]
growth rates r over the last unit = [0.3001, 0.3001]
```
<!-- /example -->

### Example 4

Invalid input is reported as `pluss::Error`: a density with the wrong number of nodes.

<!-- example: natsci/reference/age_structured/simulate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  try {
    age::simulate(pluss::make_series({1.0, 0.5, 0.25}), model, grid, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: age_structured::simulate: steps >= 0 and one density value per age node
```
<!-- /example -->

## See Also

- [`age::trajectory`](trajectory.md) records every step.
- [`age::euler_lotka`](euler_lotka.md) gives the growth rate the simulation approaches.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="step.html">
    <span class="label">Previous</span>
    <span class="title">step</span>
  </a>
  <a class="next-link" href="trajectory.html">
    <span class="label">Next</span>
    <span class="title">trajectory</span>
  </a>
</div>
<!-- apiref:nav:end -->
