# `hemo::windkessel_capacitor_step`

[Back to Haemodynamics](../hemodynamics.md)

Advances the capacitor pressure of a Windkessel exactly over one step with constant flow.

## Signature

```cpp
pluss::Series hemo::windkessel_capacitor_step(
    const pluss::Series& pc,
    const pluss::Series& flow,
    double dt,
    const Coeff& resistance,
    const Coeff& compliance);
```

## What It Does

With the inflow `Q` held constant over a step `dt`, the capacitor equation `C dPc/dt = Q - Pc/R` has the exact solution

```{math}
P_c(t + \Delta t) = P_c\,e^{-\Delta t/RC} + R\,Q\,(1 - e^{-\Delta t/RC}).
```

This is an exponential integrator: it stays exact and stable however large `dt / (R C)` is, so a stiff small `R C` needs no tiny time step. Call it once per step with the flow sampled for that step. Pressure at the aortic root is `Pc + Zc Q` for the three-element model.

## Parameters

`pc`
: Capacitor pressure at the start of the step, any shape.

`flow`
: Inflow during the step, same shape as `pc` (or broadcastable).

`dt`
: Step length, positive.

`resistance`
: Peripheral resistance `R`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`compliance`
: Compliance `C`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

## Returns

A `Series` shaped like `pc`: the capacitor pressure at `t + dt`.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

Constant flow `Q = 2` into `R = 1.5`: the pressure approaches the steady value `R Q = 3` with time constant `R C`.

<!-- example: natsci/reference/hemodynamics/windkessel_capacitor_step_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  auto p = pluss::make_series({0.0});
  const auto q = pluss::make_series({2.0});
  for (int step = 0; step <= 5; ++step) {
    out.writeln("t =", step, " Pc =", p.items<double>());
    p = hemo::windkessel_capacitor_step(p, q, 1.0, 1.5, 1.0);
  }
  out.writeln("steady value R Q =", 1.5 * 2.0);
}
```

Output

```text
t = 0  Pc = [0.000000]
t = 1  Pc = [1.459749]
t = 2  Pc = [2.209209]
t = 3  Pc = [2.593994]
t = 4  Pc = [2.791550]
t = 5  Pc = [2.892978]
steady value R Q = 3.000000
```
<!-- /example -->

### Example 2

The step is exact, so ten steps of 0.1 and one step of 1 give the same pressure to rounding.

<!-- example: natsci/reference/hemodynamics/windkessel_capacitor_step_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(12));
  const auto q = pluss::make_series({1.3});
  auto small = pluss::make_series({0.7});
  for (int i = 0; i < 10; ++i)
    small = hemo::windkessel_capacitor_step(small, q, 0.1, 0.9, 1.1);
  const auto big = hemo::windkessel_capacitor_step(pluss::make_series({0.7}), q, 1.0, 0.9, 1.1);
  out.writeln("ten steps of 0.1:", small.items<double>());
  out.writeln("one step of 1.0: ", big.items<double>());
}
```

Output

```text
ten steps of 0.1: [0.998834369932]
one step of 1.0:  [0.998834369932]
```
<!-- /example -->

### Example 3

A step far longer than `R C` does not blow up: three lanes with `dt / (R C)` of 0.1, 10 and 1000 all land on the steady value or approach it from the right side.

<!-- example: natsci/reference/hemodynamics/windkessel_capacitor_step_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto pc = pluss::make_series({0.0, 0.0, 0.0});
  const auto flow = pluss::make_series({1.0, 1.0, 1.0});
  const auto compliance = pluss::make_series({10.0, 0.1, 0.001});  // R = 1, so R C = compliance
  const auto p = hemo::windkessel_capacitor_step(pc, flow, 1.0, 1.0, compliance);
  out.writeln("dt / (R C)        =", compliance.reciprocal().items<double>());
  out.writeln("Pc after the step =", p.items<double>(), " (steady value 1)");
}
```

Output

```text
dt / (R C)        = [0.100000, 10.000000, 1000.000000]
Pc after the step = [0.095163, 0.999955, 1.000000]  (steady value 1)
```
<!-- /example -->

## See Also

- [`hemo::windkessel2_impedance`](windkessel2_impedance.md) and [`hemo::windkessel3_impedance`](windkessel3_impedance.md) give the same models in the frequency domain.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="windkessel3_impedance.html">
    <span class="label">Previous</span>
    <span class="title">windkessel3_impedance</span>
  </a>
  <a class="next-link" href="poiseuille_resistance.html">
    <span class="label">Next</span>
    <span class="title">poiseuille_resistance</span>
  </a>
</div>
<!-- apiref:nav:end -->
