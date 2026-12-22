# `growth::exponential`

[Back to Growth laws](../growth.md)

The closed-form solution of unlimited exponential growth, `n(t) = n0 exp(r t)`.

## Signature

```cpp
pluss::Series growth::exponential(
    const pluss::Series& n0,
    const Coeff& r,
    const Coeff& t);
```

## What It Does

Exponential growth has a constant per-capita rate `r`, so the density is

```{math}
n(t) = n_0\, e^{r t}.
```

Call it for the density at time `t` when nothing limits the population, or as the reference against which crowding effects are measured. A positive `r` grows, a negative `r` decays, and `r = 0` returns `n0`. The evaluation is elementwise, so any shape of `n0` and any `Series` of rates or times is handled in one call.

## Parameters

`n0`
: Initial densities. Any shape; the result has the same shape.

`r`
: Per-capita growth rate. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`t`
: Elapsed time. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with. Changing `t` moves along the curve; `t = 0` returns `n0`.

## Returns

A `Series` shaped like `n0` holding `n0 exp(r t)`.

## Errors

None are raised; the arguments are not validated. Zero or negative `n0` is allowed and simply scales the result.

## Practical Examples

### Example 1

Doubling: with `r = ln 2` the density doubles every unit of time.

<!-- example: natsci/reference/growth/exponential_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({100.0});
  const auto t = pluss::make_series({0.0, 1.0, 2.0, 3.0});
  out.writeln("t =", t.items<double>());
  out.writeln("n =", growth::exponential(n0.mul(t.mul(0.0).add(1.0)), std::log(2.0), t).items<double>());
}
```

Output

```text
t = [0.000000, 1.000000, 2.000000, 3.000000]
n = [100.000000, 200.000000, 400.000000, 800.000000]
```
<!-- /example -->

### Example 2

A negative rate is decay; the half-life is `ln 2 / |r|`. Here `r = -0.1`.

<!-- example: natsci/reference/growth/exponential_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double r = -0.1;
  const double half_life = std::log(2.0) / -r;
  const auto n = growth::exponential(pluss::make_series({80.0}), r, half_life);
  out.writeln("half-life =", half_life);
  out.writeln("n at the half-life =", n.items<double>(), " (half of 80)");
}
```

Output

```text
half-life = 6.931472
n at the half-life = [40.000000]  (half of 80)
```
<!-- /example -->

### Example 3

Series rates give each lane its own species: three growth rates from the same start at `t = 5`.

<!-- example: natsci/reference/growth/exponential_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0, 10.0, 10.0});
  const auto r = pluss::make_series({-0.2, 0.0, 0.2});
  out.writeln("r      =", r.items<double>());
  out.writeln("n(5)   =", growth::exponential(n0, r, 5.0).items<double>());
}
```

Output

```text
r      = [-0.2000, 0.0000, 0.2000]
n(5)   = [3.6788, 10.0000, 27.1828]
```
<!-- /example -->

## See Also

- [`growth::logistic`](logistic.md) limits the growth at a carrying capacity.
- [`growth::gompertz`](gompertz.md) limits it with a logarithmic law.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="logistic.html">
    <span class="label">Next</span>
    <span class="title">logistic</span>
  </a>
</div>
<!-- apiref:nav:end -->
