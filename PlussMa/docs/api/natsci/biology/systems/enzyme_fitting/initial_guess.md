# `ef::initial_guess`

[Back to Enzyme progress-curve fitting](../enzyme_fitting.md)

Starting values for fitting progress curves.

## Signature

```cpp
pluss::Series ef::initial_guess(
    const ef::ProgressData& d,
    bool product_inhibition = false);
```

## What It Does

A fit needs a starting point. The guess takes `Km` as the median of the starting concentrations and `Vmax` as 1.5 times the initial rate of decline of the curve with the highest starting concentration, estimated from its first observation; with `product_inhibition` a third constant, the inhibition constant, is also started at the median concentration. The values are crude: they are meant to lie in the basin of the fit, which the optimiser then finds. Give your own guesses when you know better, one row per guess.

`ef::ProgressData` with fields:

| Field | Type | Meaning |
|---|---|---|
| `times` | `Series` `[M]` | The observation times, increasing, after the start. |
| `substrate` | `Series` `[K, M]` | The measured substrate concentration of each of `K` progress curves at those times. |
| `initial` | `Series` `[K]` | The starting substrate concentration of each curve. |

## Parameters

`d`
: The progress curves.

`product_inhibition`
: Add a third column for the inhibition constant, for [`ef::fit_product_inhibition`](fit_product_inhibition.md).

## Returns

A `Series` `[1, 2]` (Vmax, Km) or `[1, 3]` (Vmax, Km, Kp).

## Errors

None are raised.

## Practical Examples

### Example 1

The guess for noisy curves with true `Vmax = 2`, `Km = 5`: the median starting concentration of 2, 5, 10 and 20 is 10.

<!-- example: natsci/reference/enzyme_fitting/initial_guess_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  out.writeln("guess (Vmax, Km) =", ef::initial_guess(data).reshape({2}).items<double>(), " shape =", ef::initial_guess(data).sizes());
}
```

Output

```text
guess (Vmax, Km) = [2.3735, 10.0000]  shape = [1, 2]
```
<!-- /example -->

### Example 2

With product inhibition a third column appears, started at the same median.

<!-- example: natsci/reference/enzyme_fitting/initial_guess_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  const auto g = ef::initial_guess(data, true);
  out.writeln("guess (Vmax, Km, Kp) =", g.reshape({3}).items<double>(), " shape =", g.sizes());
}
```

Output

```text
guess (Vmax, Km, Kp) = [2.3735, 10.0000, 10.0000]  shape = [1, 3]
```
<!-- /example -->

### Example 3

The guess is all a fit needs: fitting from it recovers the constants of noiseless curves.

<!-- example: natsci/reference/enzyme_fitting/initial_guess_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  const auto fit = ef::fit_integrated(exact, ef::initial_guess(exact));
  out.writeln("fitted (Vmax, Km) =", fit.fit.beta.reshape({2}).items<double>(), " converged =", fit.fit.converged.items<double>());
}
```

Output

```text
fitted (Vmax, Km) = [2.000000, 5.000000]  converged = [1.000000]
```
<!-- /example -->

## See Also

- [`ef::fit_integrated`](fit_integrated.md) and [`ef::fit_product_inhibition`](fit_product_inhibition.md) take the guess.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="fit_integrated.html">
    <span class="label">Next</span>
    <span class="title">fit_integrated</span>
  </a>
</div>
<!-- apiref:nav:end -->
