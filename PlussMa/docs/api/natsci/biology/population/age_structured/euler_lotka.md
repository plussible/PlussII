# `age::euler_lotka`

[Back to Age-structured populations](../age_structured.md)

The intrinsic growth rate, net reproductive rate and stable age density from mortality and fecundity on the age grid.

## Signature

```cpp
demography::LifeTable age::euler_lotka(
    const pluss::Series& mortality_at_nodes,
    const pluss::Series& fecundity_at_nodes,
    const age::Grid& grid);
```

## What It Does

Builds the survivorship from the mortality ([`age::survivorship`](survivorship.md)) and solves the continuous Euler-Lotka equation `integral beta(a) l(a) exp(-r a) da = 1` with trapezoid weights, by [`demography::life_table`](../demography/life_table.md). The result gives the growth rate `r` that [`age::simulate`](simulate.md) approaches for density-independent rates, so it checks a simulation or sets the stable density to start from.

## Parameters

`mortality_at_nodes`
: Mortality at the age nodes `[..., A]`.

`fecundity_at_nodes`
: Fecundity at the age nodes `[..., A]`.

`grid`
: The age grid.

## Returns

A `demography::LifeTable`; see [`demography::life_table`](../demography/life_table.md) for its fields: `r0`, `cohort_generation_time`, `r`, `lambda`, `stable_age` and `reproductive_value`.

## Errors

Raises `pluss::Error` when the two inputs differ in length.

## Practical Examples

### Example 1

Constant mortality 0.2 and fecundity 0.5: `r = beta - mu = 0.3` and `R0 = beta / mu = 2.5`, to the accuracy of the grid and of cutting the age range at 19.9.

<!-- example: natsci/reference/age_structured/euler_lotka_1.cpp -->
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
  const auto t = age::euler_lotka(ages.mul(0.0).add(0.2), ages.mul(0.0).add(0.5), grid);
  out.writeln("r  =", t.r.item<double>(), " exact 0.3");
  out.writeln("R0 =", t.r0.item<double>(), " exact 2.5");
}
```

Output

```text
r  = 0.300080  exact 0.3
R0 = 2.453368  exact 2.5
```
<!-- /example -->

### Example 2

Fecundity that starts at age 2: the growth rate and the generation time rise and fall with the delay. The equation holds at the returned rate.

<!-- example: natsci/reference/age_structured/euler_lotka_2.cpp -->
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
  const auto mu = ages.mul(0.0).add(0.2);
  const auto beta = ages.ge(2.0).to(pluss::ScalarType::Float64).mul(1.0);
  const auto t = age::euler_lotka(mu, beta, grid);
  const auto l = age::survivorship(mu, grid);
  out.writeln("r =", t.r.item<double>(), " R0 =", t.r0.item<double>(), " generation time =", t.cohort_generation_time.item<double>());
  out.writeln("integral beta l exp(-r a) =", age::total(beta.mul(l).mul(ages.mul(t.r).neg().exp()), grid).item<double>());
}
```

Output

```text
r = 0.231160  R0 = 3.291797  generation time = 6.440705
integral beta l exp(-r a) = 1.000000
```
<!-- /example -->

### Example 3

The growth rate from `euler_lotka` against the simulated one: the total of a population started from newborns grows at `r` after the transient.

<!-- example: natsci/reference/age_structured/euler_lotka_3.cpp -->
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
  const auto t = age::euler_lotka(ages.mul(0.0).add(0.2), ages.mul(0.0).add(0.5), grid);
  const auto n0 = ages.lt(1.0).to(pluss::ScalarType::Float64);
  const auto n = age::simulate(n0, model, grid, 200);
  const auto next = age::simulate(n, model, grid, 100);
  out.writeln("simulated r =", age::total(next, grid).div(age::total(n, grid)).log().div(10.0).item<double>());
  out.writeln("Euler-Lotka =", t.r.item<double>());
}
```

Output

```text
simulated r = 0.30009
Euler-Lotka = 0.30008
```
<!-- /example -->

## See Also

- [`age::survivorship`](survivorship.md) is the first stage.
- [`age::simulate`](simulate.md) is the dynamic counterpart.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="trajectory.html">
    <span class="label">Previous</span>
    <span class="title">trajectory</span>
  </a>
</div>
<!-- apiref:nav:end -->
