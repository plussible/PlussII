# `growth::gompertz`

[Back to Growth laws](../growth.md)

The closed-form solution of Gompertz growth to a carrying capacity.

## Signature

```cpp
pluss::Series growth::gompertz(
    const pluss::Series& n0,
    const Coeff& r,
    const Coeff& k,
    const Coeff& t);
```

## What It Does

Gompertz growth satisfies `dn/dt = r n ln(K / n)` and has the solution

```{math}
n(t) = K \exp\!\left(\ln\frac{n_0}{K}\, e^{-r t}\right).
```

Like the logistic curve it rises to `K`, but it is asymmetric: the fastest growth occurs at `n = K / e`, about 37 percent of the capacity, rather than at `K / 2`. Call it when growth is quick early and approaches the capacity slowly, as in tumour and tissue growth.

## Parameters

`n0`
: Initial densities, strictly positive. Any shape; the result has the same shape.

`r`
: Rate constant. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with. A larger `r` shortens the approach.

`k`
: Carrying capacity, finite and strictly positive. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`t`
: Elapsed time. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

## Returns

A `Series` shaped like `n0` holding `n(t)`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `n0` is not strictly positive, when `k` is not finite and strictly positive, or when a value is not a real floating dtype. The message names the argument.

## Practical Examples

### Example 1

The rise from 1 to the capacity 10 with `r = 0.7`; the density reaches `K` from below without crossing it.

<!-- example: natsci/reference/growth/gompertz_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto t = pluss::make_series({0.0, 1.0, 2.0, 4.0, 8.0, 16.0});
  out.writeln("t =", t.items<double>());
  out.writeln("n =", growth::gompertz(t.mul(0.0).add(1.0), 0.7, 10.0, t).items<double>());
}
```

Output

```text
t = [0.000000, 1.000000, 2.000000, 4.000000, 8.000000, 16.000000]
n = [1.000000, 3.187239, 5.667650, 8.693405, 9.915215, 9.999685]
```
<!-- /example -->

### Example 2

Gompertz against logistic at the same parameters: the Gompertz curve is ahead at every time shown and gets closer to the capacity sooner.

<!-- example: natsci/reference/growth/gompertz_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = pluss::make_series({0.5, 1.0, 2.0, 4.0, 8.0});
  const auto n0 = t.mul(0.0).add(1.0);
  out.writeln("t        =", t.items<double>());
  out.writeln("Gompertz =", growth::gompertz(n0, 0.7, 10.0, t).items<double>());
  out.writeln("logistic =", growth::logistic(n0, 0.7, 10.0, t).items<double>());
}
```

Output

```text
t        = [0.5000, 1.0000, 2.0000, 4.0000, 8.0000]
Gompertz = [1.9738, 3.1872, 5.6677, 8.6934, 9.9152]
logistic = [1.3620, 1.8284, 3.1062, 6.4629, 9.6779]
```
<!-- /example -->

### Example 3

Starts above the capacity decay to it; a Series capacity gives each lane its own ceiling.

<!-- example: natsci/reference/growth/gompertz_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({20.0, 20.0, 20.0});
  const auto k = pluss::make_series({5.0, 10.0, 15.0});
  out.writeln("K     =", k.items<double>());
  out.writeln("n(10) =", growth::gompertz(n0, 0.7, k, 10.0).items<double>());
}
```

Output

```text
K     = [5.000000, 10.000000, 15.000000]
n(10) = [5.006325, 10.006323, 15.003935]
```
<!-- /example -->

### Example 4

A start of zero is rejected because `ln(n0 / K)` is undefined; the error names the argument.

<!-- example: natsci/reference/growth/gompertz_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    growth::gompertz(pluss::make_series({0.0}), 0.7, 10.0, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: gompertz: n0 must be strictly positive
```
<!-- /example -->

## See Also

- [`growth::logistic`](logistic.md) is the symmetric S curve.
- [`growth::exponential`](exponential.md) is the unlimited limit.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="logistic.html">
    <span class="label">Previous</span>
    <span class="title">logistic</span>
  </a>
  <a class="next-link" href="theta_logistic_rate.html">
    <span class="label">Next</span>
    <span class="title">theta_logistic_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
