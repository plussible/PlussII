# `surface::isosteric_heat`

[Back to Adsorption and surface reactions](../surface.md)

Heat of adsorption from the pressure at fixed coverage.

## Signature

```cpp
pluss::Series surface::isosteric_heat(
    const std::function<pluss::Series(const pluss::Series& theta, const pluss::Series& temperature)>& pressure,
    const pluss::Series& theta,
    const pluss::Series& temperature,
    double relative_step = 1e-5);
```

## What It Does

The isosteric heat of adsorption {math}`q_{st} = RT^2(\partial\ln P/\partial T)_\theta`, found by a central difference in the temperature of the pressure at which a given coverage {math}`\theta` is reached. For a Langmuir isotherm with {math}`K = K_0e^{Q/RT}` it equals {math}`Q` at every coverage and temperature. It is the heat released when a mole adsorbs at constant coverage; a coverage-dependent heat shows a surface whose sites differ or interact.

## Parameters

`pressure`
: A function `(theta, temperature) -> pressure` that gives the pressure at which the coverage `theta` is reached at `temperature`, built from `Series` operations on arrays of lanes.

`theta`
: The coverages at which to evaluate the heat, a `Series`.

`temperature`
: The temperatures in K, a `Series` that broadcasts with `theta`.

`relative_step`
: The step of the central difference as a fraction of the temperature; the default {math}`10^{-5}` is right for an isotherm that is smooth in the temperature.

## Returns

The heat in J/mol as a `Series` of the broadcast shape of `theta` and `temperature`.

## Errors

Raises no error of its own. The function is called as given; a function that fails raises its own error.

## Practical Examples

### Example 1

A Langmuir isotherm with {math}`K = K_0e^{Q/RT}`, Q = 25 kJ/mol: the heat is Q at any coverage and temperature.

<!-- example: natsci/reference/surface/isosteric_heat_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const double q0 = 25000.0;
  const auto pressure = [&](const pluss::Series &theta, const pluss::Series &t) {
    const auto k = t.mul(gas_constant).reciprocal().mul(q0).exp().mul(1e-6);
    return theta.div(k.mul(theta.neg().add(1.0)));
  };
  const auto theta = pluss::series::make({0.1, 0.5, 0.9});
  const auto t = pluss::series::full({3}, 300.0, f64);
  out.writeln("heat =", flat(chemistry::surface::isosteric_heat(pressure, theta, t)));
}
```

Output

```text
heat = [25000.000, 25000.000, 25000.000]
```
<!-- /example -->

### Example 2

The temperatures at one coverage: the heat does not depend on the temperature when the binding constant has this form.

<!-- example: natsci/reference/surface/isosteric_heat_2.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(3));
  const double q0 = 25000.0;
  const auto pressure = [&](const pluss::Series &theta, const pluss::Series &t) {
    const auto k = t.mul(gas_constant).reciprocal().mul(q0).exp().mul(1e-6);
    return theta.div(k.mul(theta.neg().add(1.0)));
  };
  const auto theta = pluss::series::full({4}, 0.3, f64);
  const auto t = pluss::series::make({200.0, 300.0, 400.0, 500.0});
  out.writeln("heat =", flat(chemistry::surface::isosteric_heat(pressure, theta, t)));
}
```

Output

```text
heat = [25000.000, 25000.000, 25000.000, 25000.000]
```
<!-- /example -->

### Example 3

A heat that falls with the coverage, {math}`Q(\theta) = 30000(1 - \theta/2)` J/mol: the computed heat follows it.

<!-- example: natsci/reference/surface/isosteric_heat_3.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto pressure = [&](const pluss::Series &theta, const pluss::Series &t) {
    const auto q = theta.mul(0.5).neg().add(1.0).mul(30000.0);
    const auto k = t.mul(gas_constant).reciprocal().mul(q).exp().mul(1e-6);
    return theta.div(k.mul(theta.neg().add(1.0)));
  };
  const auto theta = pluss::series::make({0.05, 0.25, 0.5, 0.75});
  const auto t = pluss::series::full({4}, 300.0, f64);
  out.writeln("heat =", flat(chemistry::surface::isosteric_heat(pressure, theta, t)));
  out.writeln("Q(theta) =", flat(theta.mul(0.5).neg().add(1.0).mul(30000.0)));
}
```

Output

```text
heat = [29250.00, 26250.00, 22500.00, 18750.00]
Q(theta) = [29250.00, 26250.00, 22500.00, 18750.00]
```
<!-- /example -->

### Example 4

The step of the difference: relative steps of 0.1 and 0.01 leave errors of the heat of about 250 and 2.5 J/mol, and the default 1e-5 leaves a few millionths of a joule per mole.

<!-- example: natsci/reference/surface/isosteric_heat_4.cpp -->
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
  out.print_defaults(PrintOptions{}.sci(6));
  const double q0 = 25000.0;
  const auto pressure = [&](const pluss::Series &theta, const pluss::Series &t) {
    const auto k = t.mul(gas_constant).reciprocal().mul(q0).exp().mul(1e-6);
    return theta.div(k.mul(theta.neg().add(1.0)));
  };
  const auto theta = pluss::series::make({0.5});
  const auto t = pluss::series::make({300.0});
  for (const double step : {1e-1, 1e-2, 1e-5})
    out.writeln("relative step", step, "heat error =", flat(chemistry::surface::isosteric_heat(pressure, theta, t, step).sub(q0))[0]);
}
```

Output

```text
relative step 1.000000e-01 heat error = 2.525253e+02
relative step 1.000000e-02 heat error = 2.500250e+00
relative step 1.000000e-05 heat error = 2.224970e-06
```
<!-- /example -->

## See Also

- [`surface::langmuir`](langmuir.md) is the isotherm used in the examples.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="specific_surface_area.html">
    <span class="label">Previous</span>
    <span class="title">specific_surface_area</span>
  </a>
  <a class="next-link" href="langmuir_hinshelwood_rate.html">
    <span class="label">Next</span>
    <span class="title">langmuir_hinshelwood_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
