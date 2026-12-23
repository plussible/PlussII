# `surface::langmuir_competitive`

[Back to Adsorption and surface reactions](../surface.md)

Coverages of several gases that compete for the same sites.

## Signature

```cpp
pluss::Series surface::langmuir_competitive(
    const pluss::Series& pressures,
    const pluss::Series& k);
```

## What It Does

The coverage of each of {math}`S` gases that adsorb on the same sites, {math}`\theta_i = K_iP_i/(1 + \sum_j K_jP_j)`. The sum of the coverages is below one, and the fraction of free sites is {math}`1/(1 + \sum_jK_jP_j)`. A gas that is held strongly takes sites from the others. With one gas it is [`surface::langmuir`](langmuir.md).

## Parameters

`pressures`
: The partial pressures, a `Series` whose last axis has one entry per gas; leading axes are lanes (states).

`k`
: The binding constants, a `Series` of shape `[S]` or of the shape of `pressures`.

## Returns

A `Series` of the shape of `pressures`: the coverage of each gas.

## Errors

Raises no error of its own. Negative pressures or constants are not checked; they give coverages without meaning.

## Practical Examples

### Example 1

Two gases of binding constants 4 and 1 per bar at 1 bar each: the strongly held gas covers four times as much of the surface, and 1/6 of the sites are free.

<!-- example: natsci/reference/surface/langmuir_competitive_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = pluss::series::make({1.0, 1.0});
  const auto k = pluss::series::make({4.0, 1.0});
  const auto theta = chemistry::surface::langmuir_competitive(p, k);
  out.writeln("coverages =", flat(theta), " free sites =", 1.0 - flat(theta.sum())[0], " 1/(1 + sum K P) =", 1.0 / 6.0);
}
```

Output

```text
coverages = [0.6667, 0.1667]  free sites = 0.1667  1/(1 + sum K P) = 0.1667
```
<!-- /example -->

### Example 2

Many states at once: the last axis is the gases and the first the states. Increasing the pressure of the second gas takes sites from the first.

<!-- example: natsci/reference/surface/langmuir_competitive_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = pluss::series::make({{1.0, 0.0}, {1.0, 1.0}, {1.0, 10.0}});
  const auto k = pluss::series::make({4.0, 1.0});
  const auto theta = chemistry::surface::langmuir_competitive(p, k);
  out.writeln("shape =", theta.sizes());
  out.writeln("coverage of the first gas =", flat(theta.select(1, 0)));
  out.writeln("coverage of the second gas =", flat(theta.select(1, 1)));
}
```

Output

```text
shape = [3, 2]
coverage of the first gas = [0.8000, 0.6667, 0.2667]
coverage of the second gas = [0.0000, 0.1667, 0.6667]
```
<!-- /example -->

### Example 3

With a single gas the competitive law is the Langmuir law.

<!-- example: natsci/reference/surface/langmuir_competitive_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto p = pluss::series::make({0.1, 0.5, 2.0}).reshape({3, 1});
  const auto k = pluss::series::make({2.0});
  const auto both = chemistry::surface::langmuir_competitive(p, k).reshape({3});
  const auto one = chemistry::surface::langmuir(p.reshape({3}), 2.0);
  out.writeln("competitive =", flat(both));
  out.writeln("Langmuir    =", flat(one));
}
```

Output

```text
competitive = [0.16667, 0.50000, 0.80000]
Langmuir    = [0.16667, 0.50000, 0.80000]
```
<!-- /example -->

## See Also

- [`surface::langmuir`](langmuir.md) for one gas.
- [`surface::langmuir_hinshelwood_rate`](langmuir_hinshelwood_rate.md) and [`surface::eley_rideal_rate`](eley_rideal_rate.md) use the coverages.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="langmuir.html">
    <span class="label">Previous</span>
    <span class="title">langmuir</span>
  </a>
  <a class="next-link" href="freundlich.html">
    <span class="label">Next</span>
    <span class="title">freundlich</span>
  </a>
</div>
<!-- apiref:nav:end -->
