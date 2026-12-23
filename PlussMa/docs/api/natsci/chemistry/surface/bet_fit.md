# `surface::bet_fit`

[Back to Adsorption and surface reactions](../surface.md)

Monolayer loading and BET constant from measured loadings.

## Signature

```cpp
surface::BetFit surface::bet_fit(
    const pluss::Series& x,
    const pluss::Series& q);
```

## What It Does

Fits the linear form of the BET isotherm, {math}`x/(q(1-x)) = 1/(q_mc) + (c-1)x/(q_mc)`, by least squares over the last axis, and recovers the monolayer loading {math}`q_m = 1/(\text{slope}+\text{intercept})` and the constant {math}`c = \text{slope}/\text{intercept} + 1`. Give it points in the range where the form is linear, usually {math}`0.05 < x < 0.35`; outside it the fit degrades, which the returned {math}`R^2` shows. Each leading axis gives its own fit.

`surface::BetFit` with fields:

| Field | Type | Meaning |
|---|---|---|
| `monolayer` | `pluss::Series` | The monolayer loading {math}`q_m`, in the unit of `q`. |
| `c` | `pluss::Series` | The BET constant. |
| `r_squared` | `pluss::Series` | The coefficient of determination of the linear fit. |

## Parameters

`x`
: The relative pressures, a `Series` whose last axis holds the points of one isotherm; leading axes are separate isotherms.

`q`
: The loadings at those points, of the same shape.

## Returns

A `surface::BetFit` whose fields have the shape of `x` without its last axis.

## Errors

Raises no error of its own. Fewer than two points, or points with a repeated relative pressure, give values that are not numbers.

## Practical Examples

### Example 1

Loadings computed with q_m = 2 mol/kg and c = 50 over the linear range: the fit returns both and R squared is 1.

<!-- example: natsci/reference/surface/bet_fit_1.cpp -->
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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto x = pluss::series::make({0.05, 0.1, 0.15, 0.2, 0.25, 0.3});
  const auto q = chemistry::surface::bet(x, 50.0).mul(2.0);
  const auto fit = chemistry::surface::bet_fit(x, q);
  out.writeln("monolayer =", fit.monolayer.item<double>(), " c =", fit.c.item<double>(), " R^2 =", fit.r_squared.item<double>());
}
```

Output

```text
monolayer = 2.000000  c = 50.000000  R^2 = 1.000000
```
<!-- /example -->

### Example 2

Two isotherms in one call, with different constants: the leading axis gives a fit each.

<!-- example: natsci/reference/surface/bet_fit_2.cpp -->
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
  const auto x = pluss::series::make({0.05, 0.1, 0.15, 0.2, 0.25, 0.3});
  const auto first = chemistry::surface::bet(x, 30.0).mul(1.5).unsqueeze(0);
  const auto second = chemistry::surface::bet(x, 120.0).mul(4.0).unsqueeze(0);
  const auto q = first.unite(std::vector<pluss::Series>{second}, 0);
  const auto fit = chemistry::surface::bet_fit(x.unsqueeze(0).expand({2, 6}, true), q);
  out.writeln("monolayer =", flat(fit.monolayer), " c =", flat(fit.c));
}
```

Output

```text
monolayer = [1.50000, 4.00000]  c = [30.00000, 120.00000]
```
<!-- /example -->

### Example 3

Points outside the linear range: fitting up to x = 0.9 of an isotherm with a finite number of layers (n = 4) lowers R squared to about 0.75, and the recovered monolayer loading and constant are not the true ones (the constant is even negative).

<!-- example: natsci/reference/surface/bet_fit_3.cpp -->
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
  const auto x = pluss::series::make({0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9});
  const auto q = chemistry::surface::bet(x, 50.0, 4.0).mul(2.0);
  const auto fit = chemistry::surface::bet_fit(x, q);
  out.writeln("monolayer =", fit.monolayer.item<double>(), " c =", fit.c.item<double>(), " R^2 =", fit.r_squared.item<double>());
}
```

Output

```text
monolayer = 0.64483  c = -5.85793  R^2 = 0.74679
```
<!-- /example -->

### Example 4

The same isotherm cut to the linear range gives values close to the true 2 and 50 and an R squared near 1; the small difference is the finite-layer correction.

<!-- example: natsci/reference/surface/bet_fit_4.cpp -->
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
  const auto x = pluss::series::make({0.05, 0.1, 0.15, 0.2, 0.25, 0.3});
  const auto q = chemistry::surface::bet(x, 50.0, 4.0).mul(2.0);
  const auto fit = chemistry::surface::bet_fit(x, q);
  out.writeln("monolayer =", fit.monolayer.item<double>(), " c =", fit.c.item<double>(), " R^2 =", fit.r_squared.item<double>());
}
```

Output

```text
monolayer = 1.95217  c = 59.35641  R^2 = 0.99977
```
<!-- /example -->

## See Also

- [`surface::bet`](bet.md) is the isotherm that is fitted.
- [`surface::specific_surface_area`](specific_surface_area.md) uses the monolayer loading.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bet.html">
    <span class="label">Previous</span>
    <span class="title">bet</span>
  </a>
  <a class="next-link" href="specific_surface_area.html">
    <span class="label">Next</span>
    <span class="title">specific_surface_area</span>
  </a>
</div>
<!-- apiref:nav:end -->
