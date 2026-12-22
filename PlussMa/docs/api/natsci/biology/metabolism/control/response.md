# `ctl::response`

[Back to Metabolic control analysis](../control.md)

The response of the steady state to a change of parameters.

## Signature

```cpp
pluss::Series ctl::response(
    const pluss::Series& control_coefficients,
    const pluss::Series& dv_dp);
```

## What It Does

A parameter changes the steady state only through the rates it enters. The response coefficient is the control coefficient times the derivative of the rates with respect to the parameter, `R = C dv/dp`: the change of a steady-state flux or concentration per unit change of the parameter. Pass the flux coefficients for flux responses or the concentration coefficients for concentration responses.

## Parameters

`control_coefficients`
: `flux` or `concentration` of [`ctl::coefficients`](coefficients.md), `[..., R, R]` or `[..., S, R]`.

`dv_dp`
: The derivatives of the rates with respect to the parameters, `[..., R, P]`.

## Returns

A `Series` `[..., R, P]` or `[..., S, P]`.

## Errors

None are raised.

## Practical Examples

### Example 1

The flux response to the rate constant of the last enzyme, `k3 = 1.5`, whose rate is `k3 S2` so that `dv3/dk3 = S2 = 0.94118`. Checked by solving the steady state at `k3 = 1.5001`.

<!-- example: natsci/reference/control/response_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto c = ctl::coefficients(stoich, elasticity);
  const auto dv = pluss::make_series({0.0, 0.0, 16.0 / 17.0}).reshape({3, 1});
  out.writeln("flux response =", ctl::response(c.flux, dv).select(0, 0).items<double>());
  const double h = 1e-5;
  const auto shifted = [&](const pluss::Series &x) { return pluss::series::pile({x.select(-1, 0).mul(-0.5).add(2.0), x.select(-1, 0).mul(2.0).sub(x.select(-1, 1)), x.select(-1, 1).mul(1.5 + h)}, -1); };
  const auto s = ctl::steady_state(shifted, stoich, pluss::make_series({1.0, 1.0}), none, none);
  out.writeln("finite difference =", (s.state.items<double>()[1] * (1.5 + h) - 1.5 * (16.0 / 17.0)) / h);
}
```

Output

```text
flux response = [0.11073]
finite difference = 0.11073
```
<!-- /example -->

### Example 2

Two parameters at once: the supply `X0` (which enters R1 as `dv1/dX0 = 1`) and `k3`. The flux responses are the columns of a `[3, 2]` matrix.

<!-- example: natsci/reference/control/response_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto c = ctl::coefficients(stoich, elasticity);
  const auto dv = pluss::make_series({1.0, 0.0,   0.0, 0.0,   0.0, 16.0 / 17.0}).reshape({3, 2});
  const auto r = ctl::response(c.flux, dv);
  out.writeln("shape =", r.sizes());
  out.writeln("flux response to X0 =", r.select(1, 0).items<double>(), " closed =", 12.0 / 17.0);
  out.writeln("flux response to k3 =", r.select(1, 1).items<double>());
}
```

Output

```text
shape = [3, 2]
flux response to X0 = [0.70588, 0.70588, 0.70588]  closed = 0.70588
flux response to k3 = [0.11073, 0.11073, 0.11073]
```
<!-- /example -->

### Example 3

Concentration responses: raising the supply `X0` by one unit raises S1 and S2 by the amounts of the closed form `S1 = 10/17 X0 `, `S2 = 8/17 X0`.

<!-- example: natsci/reference/control/response_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto c = ctl::coefficients(stoich, elasticity);
  const auto dv = pluss::make_series({1.0, 0.0, 0.0}).reshape({3, 1});
  out.writeln("response of S1, S2 =", ctl::response(c.concentration, dv).reshape({2}).items<double>(), " closed =", std::vector<double>{10.0 / 17.0, 8.0 / 17.0});
}
```

Output

```text
response of S1, S2 = [0.58824, 0.47059]  closed = [0.58824, 0.47059]
```
<!-- /example -->

## See Also

- [`ctl::coefficients`](coefficients.md) gives the control coefficients.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="steady_state.html">
    <span class="label">Previous</span>
    <span class="title">steady_state</span>
  </a>
</div>
<!-- apiref:nav:end -->
