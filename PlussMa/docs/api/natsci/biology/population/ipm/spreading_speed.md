# `ipm::spreading_speed`

[Back to Integral projection models](../ipm.md)

The asymptotic spreading speed of an integrodifference equation.

## Signature

```cpp
pluss::Series ipm::spreading_speed(
    const pluss::Series& ln_r0,
    const std::function<pluss::Series(const pluss::Series&)>& mgf,
    double s_max,
    int iterations = 200);
```

## What It Does

For `n_{t+1}(x) = integral k(x - y) g(n_t(y)) dy` with `g'(0) = R0`, a population that starts in a small region spreads as a travelling wave at speed `c* = min over s > 0 of ln(R0 M(s)) / s`, where `M(s)` is the moment generating function of the dispersal kernel. The minimum is found by golden-section search, for all lanes at once. Gaussian dispersal of standard deviation `sigma` gives `c* = sigma sqrt(2 ln R0)`.

## Parameters

`ln_r0`
: `ln R0` for each lane, positive: a population with `R0 <= 1` does not spread. Raising it raises the speed.

`mgf`
: The moment generating function `M(s)` of the dispersal kernel, elementwise in `s`.

`s_max`
: Upper end of the search interval for `s`. It must exceed the minimiser; a larger value is safe. Heavier-tailed kernels move the minimiser to smaller `s`.

`iterations`
: Golden-section steps; 200 gives full double precision.

## Returns

A `Series` shaped like `ln_r0` of speeds, in the units of the dispersal distance per step.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when any `ln R0` is not positive.

## Practical Examples

### Example 1

Gaussian dispersal of standard deviation 2 and `R0 = 3`: the search against the closed form `sigma sqrt(2 ln R0)`.

<!-- example: natsci/reference/ipm/spreading_speed_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double sigma = 2.0;
  const auto mgf = [&](const pluss::Series &s) { return s.square().mul(0.5 * sigma * sigma).exp(); };
  const auto ln_r0 = pluss::make_series({std::log(3.0)});
  out.writeln("speed =", ipm::spreading_speed(ln_r0, mgf, 5.0).items<double>(), " exact", sigma * std::sqrt(2.0 * std::log(3.0)));
}
```

Output

```text
speed = [2.96460761]  exact 2.96460761
```
<!-- /example -->

### Example 2

A batch of reproductive numbers: the speed grows as `sqrt(ln R0)`.

<!-- example: natsci/reference/ipm/spreading_speed_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mgf = [](const pluss::Series &s) { return s.square().mul(0.5).exp(); };
  const auto ln_r0 = pluss::make_series({0.1, 0.5, 1.0, 2.0});
  out.writeln("ln R0 =", ln_r0.items<double>());
  out.writeln("speed =", ipm::spreading_speed(ln_r0, mgf, 10.0).items<double>());
  out.writeln("exact =", ln_r0.mul(2.0).sqrt().items<double>());
}
```

Output

```text
ln R0 = [0.100000, 0.500000, 1.000000, 2.000000]
speed = [0.447214, 1.000000, 1.414214, 2.000000]
exact = [0.447214, 1.000000, 1.414214, 2.000000]
```
<!-- /example -->

### Example 3

A fat-tailed kernel: the Laplace kernel of scale `b` has `M(s) = 1 / (1 - b^2 s^2)` for `s < 1/b`, and the speed exceeds the Gaussian speed of the same variance. A non-positive `ln R0` is rejected.

<!-- example: natsci/reference/ipm/spreading_speed_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double b = 1.0;
  const auto laplace = [&](const pluss::Series &s) { return s.square().mul(-b * b).add(1.0).reciprocal(); };
  const auto gaussian = [&](const pluss::Series &s) { return s.square().mul(b * b).exp(); };
  const auto ln_r0 = pluss::make_series({1.0});
  out.writeln("Laplace  =", ipm::spreading_speed(ln_r0, laplace, 1.0 / b).items<double>());
  out.writeln("Gaussian =", ipm::spreading_speed(ln_r0, gaussian, 10.0).items<double>(), " of equal variance 2 b^2");
  try {
    ipm::spreading_speed(pluss::make_series({0.0}), gaussian, 10.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
Laplace  = [2.381653]
Gaussian = [2.000000]  of equal variance 2 b^2
natsci: ipm::spreading_speed: ln R0 must be positive (a population with R0 <= 1 does not spread)
```
<!-- /example -->

## See Also

- [`ipm::net_reproductive_rate`](net_reproductive_rate.md) gives `R0` for a structured population.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="net_reproductive_rate.html">
    <span class="label">Previous</span>
    <span class="title">net_reproductive_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
