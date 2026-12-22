<!-- generated from objective_analytic.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3cf58b0699b3 -->

# `ProblemBuilder::objective_analytic`

[Back to `optim::ProblemBuilder`](../ProblemBuilder.md)

Sets the objective to a function that returns the value together with its gradient.

## Signature

```cpp
optim::ProblemBuilder &optim::ProblemBuilder::objective_analytic(std::function<std::pair<pluss::Series, optim::ParameterPack<pluss::Series>>(const optim::ParameterPack<pluss::Series> &)> fn);
```

## What It Does

Use it when the gradient has a closed form that is cheaper or more accurate than recording the computation. `fn` returns `(value, gradient)`, where the gradient is a pack with exactly the layout of the parameters (`optim::pack_series(g)` for a single block). Nothing is differentiated automatically for the objective. The gradient does not have to be a formula: an objective that cannot be recorded, such as one computed by outside code or by a simulation that resamples, can hand over a numerical gradient (a difference quotient built from extra evaluations of the objective), as Examples 4 and 5 show. An objective that is written with ordinary `Series` operations needs none of this: pass it to [`objective`](objective.md) and it is differentiated automatically. If the gradient is wrong, the solver converges to a wrong point or stalls; [`audit_optima_derivatives`](../audit_optima_derivatives.md) compares an analytic gradient with the automatic one.

## Parameters

`fn`
: Returns `(value, gradient)` for a parameter pack.

## Returns

The same builder, for chaining.

## Practical Examples

### Example 1

A quadratic with its gradient. `Σ (xᵢ − cᵢ)²` has gradient `2(x − c)`.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const pluss::Series c = pluss::series::make({1.0, -2.0});
  const optim::OptimaState result = optim::optima(
      optim::problem().objective_analytic([&](const Pack &p) { const pluss::Series d = p.at("x") - c; return std::pair{d.square().sum(), optim::pack_series(2.0 * d)}; }),
      pluss::series::make({0.0, 0.0}));
  out.writeln("x =", result.params.at("x").items<double>());
}
```

Output

```text
x = [1.0000, -2.0000]
```

### Example 2

Two blocks: the gradient pack names both. Minimise `a² + 3b²` over `a + b = 1` (a linear row).

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const Pack start = optim::pack_scalars({{"a", pluss::make_series(0.0)}, {"b", pluss::make_series(0.0)}});
  const optim::OptimaState result = optim::optima(
      optim::problem()
          .objective_analytic([](const Pack &p) {
            const pluss::Series a = p.at("a"), b = p.at("b");
            return std::pair{a.square() + 3.0 * b.square(), optim::pack_scalars({{"a", 2.0 * a.sum()}, {"b", 6.0 * b.sum()}})};
          })
          .ln_eq(pluss::series::make({{1.0, 1.0}}), pluss::series::make({1.0})),
      start);
  out.writeln("a =", result.params.at("a").items<double>(), " b =", result.params.at("b").items<double>());
}
```

Output

```text
a = [0.7500]  b = [0.2500]
```

### Example 3

Checking the gradient. A deliberately wrong gradient is caught by the audit.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const Pack at = optim::pack_series(pluss::series::make({1.0, 2.0}));
  const auto make = [](double scale) {
    return optim::problem().objective_analytic([scale](const Pack &p) { return std::pair{p.at("x").square().sum(), optim::pack_series(scale * p.at("x"))}; })
        .objective([](const Pack &p) { return p.at("x").square().sum(); }).build();
  };
  out.writeln("correct gradient  passes:", optim::audit_optima_derivatives(make(2.0), at).passed);
  out.writeln("wrong gradient    passes:", optim::audit_optima_derivatives(make(3.0), at).passed);
}
```

Output

```text
correct gradient  passes: true
wrong gradient    passes: false
```

### Example 4

A numerical gradient for an objective the solver cannot record. The function below reads the parameters as plain numbers, so there is nothing to differentiate; the forward difference `(f(x + h·eᵢ) − f(x)) / h`, with step `h = √ε · max(|xᵢ|, 1)`, supplies the gradient instead. The minimum of this function is `(1, 1)`.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>
#include <limits>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto black_box = [](const pluss::Series &x) {
    const auto v = x.items<double>();
    const double a = 1.0 - v[0], b = v[1] - v[0] * v[0];
    return a * a + 100.0 * b * b;
  };
  const optim::OptimaState result = optim::optima(
      optim::problem().objective_analytic([&](const Pack &p) {
        const pluss::Series x = p.at("x");
        const double f0 = black_box(x);
        const pluss::Series axes = pluss::series::eye(2, pluss::ScalarType::Float64);
        const double eps = std::sqrt(std::numeric_limits<double>::epsilon());
        const auto v = x.items<double>();
        const double h0 = eps * std::max(std::abs(v[0]), 1.0), h1 = eps * std::max(std::abs(v[1]), 1.0);
        const pluss::Series g = pluss::series::make({(black_box(x + h0 * axes.select(0, 0)) - f0) / h0,
                                                      (black_box(x + h1 * axes.select(0, 1)) - f0) / h1});
        return std::pair{pluss::make_series(f0), optim::pack_series(g)};
      }),
      pluss::series::make({-1.2, 1.0}));
  out.writeln("x =", result.params.at("x").items<double>());
  out.writeln("iterations =", result.iteration, " evaluations =", result.function_evaluations);
}
```

Output

```text
x = [0.999988, 0.999975]
iterations = 36  evaluations = 43
```

### Example 5

The numerical gradient against the automatic one. The same function is written twice: once with `Series` operations, which [`objective`](objective.md) differentiates exactly, and once as the black box of Example 4 with a central difference `(f(x + h·eᵢ) − f(x − h·eᵢ)) / (2h)`. Both runs reach the minimum, and here they take the same number of iterations and evaluations, because a central difference with this step is as good as the exact gradient for this solver.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto black_box = [](const pluss::Series &x) {
    const auto v = x.items<double>();
    const double a = 1.0 - v[0], b = v[1] - v[0] * v[0];
    return a * a + 100.0 * b * b;
  };
  const pluss::Series start = pluss::series::make({-1.2, 1.0});

  const optim::OptimaState automatic = optim::optima(
      optim::problem().objective([](const Pack &p) {
        const pluss::Series x = p.at("x");
        const pluss::Series a = 1.0 - x.select(0, 0), b = x.select(0, 1) - x.select(0, 0).square();
        return a.square() + 100.0 * b.square();
      }),
      start);

  const optim::OptimaState numerical = optim::optima(
      optim::problem().objective_analytic([&](const Pack &p) {
        const pluss::Series x = p.at("x");
        const pluss::Series axes = pluss::series::eye(2, pluss::ScalarType::Float64);
        const double h = std::cbrt(2.220446049250313e-16);
        const pluss::Series e0 = h * axes.select(0, 0), e1 = h * axes.select(0, 1);
        const pluss::Series g = pluss::series::make({(black_box(x + e0) - black_box(x - e0)) / (2.0 * h),
                                                      (black_box(x + e1) - black_box(x - e1)) / (2.0 * h)});
        return std::pair{pluss::make_series(black_box(x)), optim::pack_series(g)};
      }),
      start);

  out.writeln("automatic  x =", automatic.params.at("x").items<double>(), " iterations =", automatic.iteration, " evaluations =", automatic.function_evaluations);
  out.writeln("numerical  x =", numerical.params.at("x").items<double>(), " iterations =", numerical.iteration, " evaluations =", numerical.function_evaluations);
}
```

Output

```text
automatic  x = [0.999990, 0.999980]  iterations = 36  evaluations = 43
numerical  x = [0.999990, 0.999980]  iterations = 36  evaluations = 43
```

## See Also

- [`objective`](objective.md): automatic differentiation
- [`ProblemBuilder`](Introduction.md): the builder
- [`optima`](../optima.md): solves the problem

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="objective.html">
    <span class="label">Previous</span>
    <span class="title">objective</span>
  </a>
  <a class="next-link" href="ubs.html">
    <span class="label">Next</span>
    <span class="title">ubs</span>
  </a>
</div>
<!-- apiref:nav:end -->
