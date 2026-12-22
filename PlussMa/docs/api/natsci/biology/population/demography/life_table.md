# `demo::life_table`

[Back to Demography](../demography.md)

Solve the Euler-Lotka equation for a life table: the growth rate, stable age distribution and reproductive values.

## Signature

```cpp
demography::LifeTable demography::life_table(
    const pluss::Series& l,
    const pluss::Series& m,
    const pluss::Series& ages = pluss::series::undefined(),
    std::int64_t newton_steps = 60,
    const pluss::Series& weights = pluss::series::undefined());
```

## What It Does

Takes the survivorship `l_x` and fecundity `m_x` at each age, and finds the intrinsic rate of increase `r` that solves the Euler-Lotka equation

```{math}
\sum_x l_x\, m_x\, e^{-r x} = 1
```

by Newton's method. From `r` it gives `lambda = e^r`, the net reproductive rate `R0 = sum l m`, the cohort generation time `sum x l m / R0`, the stable age distribution and Fisher's reproductive value. With `weights` it approximates the continuous-age equation by quadrature.

## Parameters

`l`
: Survivorship at each age `[..., X]`, with `l = 1` at birth.

`m`
: Fecundity at each age `[..., X]`.

`ages`
: Ages of the entries. Default `0, 1, ..., X - 1`. Change it for unequal age intervals.

`newton_steps`
: Newton iterations. The default is ample; raise it only for extreme tables.

`weights`
: Quadrature weights per age, default 1 for discrete ages. For a midpoint grid of width `h` pass `h` to approximate the continuous equation.

## Returns

A `demography::LifeTable` with fields:

| Field | Type | Meaning |
|---|---|---|
| `r0` | `Series` | Net reproductive rate `sum l m`. |
| `cohort_generation_time` | `Series` | `sum x l m / R0`. |
| `r` | `Series` | Intrinsic rate of increase. |
| `lambda` | `Series` | `exp(r)`. |
| `stable_age` | `Series` | Stable age distribution `[..., X]`, summing to 1. |
| `reproductive_value` | `Series` | Fisher's reproductive value `[..., X]`. |

## Errors

Raises `pluss::Error` when `l` and `m` do not have the same number of ages.

## Practical Examples

### Example 1

A cohort that survives with probability 0.8 per age and reproduces from age 2: the Euler-Lotka equation holds at the returned rate.

<!-- example: natsci/reference/demography/life_table_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto ages = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);
  const auto l = ages.mul(std::log(0.8)).exp();
  const auto m = pluss::make_series({0.0, 0.0, 1.5, 2.0, 2.0, 1.0});
  const auto t = demo::life_table(l, m);
  out.writeln("R0 =", t.r0.item<double>(), " generation time =", t.cohort_generation_time.item<double>());
  out.writeln("r  =", t.r.item<double>(), " lambda =", t.lambda.item<double>());
  out.writeln("sum l m e^(-r x) =", l.mul(m).mul(ages.mul(t.r).neg().exp()).sum().item<double>());
}
```

Output

```text
R0 = 3.130880  generation time = 3.164350
r  = 0.381635  lambda = 1.464677
sum l m e^(-r x) = 1.000000
```
<!-- /example -->

### Example 2

The stable age distribution and the reproductive value of each age.

<!-- example: natsci/reference/demography/life_table_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto ages = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);
  const auto l = ages.mul(std::log(0.8)).exp();
  const auto m = pluss::make_series({0.0, 0.0, 1.5, 2.0, 2.0, 1.0});
  const auto t = demo::life_table(l, m);
  out.writeln("stable age distribution =", t.stable_age.items<double>());
  out.writeln("sum                     =", t.stable_age.sum().item<double>());
  out.writeln("reproductive value      =", t.reproductive_value.items<double>());
}
```

Output

```text
stable age distribution = [0.4662, 0.2546, 0.1391, 0.0760, 0.0415, 0.0227]
sum                     = 1.0000
reproductive value      = [1.0000, 1.8308, 3.3520, 3.3907, 2.5462, 1.0000]
```
<!-- /example -->

### Example 3

Two life tables at once, and an explicit set of ages: half-year steps with matching weights give the continuous-age solution of a table scaled to half-year width.

<!-- example: natsci/reference/demography/life_table_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto ages = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);
  const auto l = ages.mul(std::log(0.8)).exp();
  const auto m1 = pluss::make_series({0.0, 0.0, 1.5, 2.0, 2.0, 1.0});
  const auto both_m = pluss::series::pile({m1, m1.mul(1.5)}, 0);
  const auto both_l = pluss::series::pile({l, l}, 0);
  const auto t = demo::life_table(both_l, both_m);
  out.writeln("R0 =", t.r0.items<double>());
  out.writeln("r  =", t.r.items<double>());
  const auto half = demo::life_table(l, m1, ages.mul(0.5), 60, ages.mul(0.0).add(0.5));
  out.writeln("half-year ages: r =", half.r.item<double>());
}
```

Output

```text
R0 = [3.130880, 4.696320]
r  = [0.381635, 0.527914]
half-year ages: r = 0.289506
```
<!-- /example -->

### Example 4

A mismatch between the survivorship and fecundity lengths is rejected.

<!-- example: natsci/reference/demography/life_table_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    demo::life_table(pluss::make_series({1.0, 0.8, 0.64}), pluss::make_series({0.0, 1.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: life_table: l and m must have the same number of ages
```
<!-- /example -->

## See Also

- [`structured::leslie`](../structured/leslie.md) is the matrix form of the same model.
- [`demography::net_reproductive_rate`](net_reproductive_rate.md) gives `R0` from a matrix.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="damping_ratio.html">
    <span class="label">Previous</span>
    <span class="title">damping_ratio</span>
  </a>
  <a class="next-link" href="ltre_fixed.html">
    <span class="label">Next</span>
    <span class="title">ltre_fixed</span>
  </a>
</div>
<!-- apiref:nav:end -->
