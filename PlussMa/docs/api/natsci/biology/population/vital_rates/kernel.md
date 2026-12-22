# `vr::kernel`

[Back to Vital rates to projection](../vital_rates.md)

The survival-growth and fecundity matrices of the fitted model on a mesh.

## Signature

```cpp
vr::Kernel vr::kernel(
    const vr::Fit& f,
    const ipm::Mesh& mesh);
```

## What It Does

Evaluates the fitted rates at the mesh nodes and builds the two parts of the projection matrix: `P`, with entries `h s(z_j) G(z_i | z_j)`, and `F`, with entries `h f(z_j) D(z_i)`, where `G` is the Gaussian growth density and `D` the Gaussian recruit-size density. They are kept apart because [`ipm::life_expectancy`](../ipm/life_expectancy.md) and [`ipm::net_reproductive_rate`](../ipm/net_reproductive_rate.md) need them separately; `total()` gives `P + F`.

## Parameters

`f`
: A fit from [`vr::fit`](fit.md).

`mesh`
: The mesh from [`ipm::mesh`](../ipm/mesh.md); it should cover the range of sizes the model produces.

## Returns

`vr::Kernel` with members:

| Member | Type | Meaning |
|---|---|---|
| `survival_growth` | `Series` `[n, n]` | `P`. |
| `fecundity` | `Series` `[n, n]` | `F`. |
| `total()` | `Series` `[n, n]` | `P + F`, the matrix for [`ipm::analyze`](../ipm/analyze.md). |

## Errors

None are raised.

## Practical Examples

### Example 1

The survival part: each column of `P` sums to the fitted survival probability at that size, near the true `sigmoid(-3 + 0.7 z)`.

<!-- example: natsci/reference/vital_rates/kernel_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 3000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 3000;
  const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
  const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
  const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
  const auto mu = z.mul(0.35).sub(1.5).exp();
  const auto u = pluss::series::rand({n}, f64, 4);
  auto term = mu.neg().exp();
  auto cdf = term;
  auto count = u.gt(cdf).to(f64);
  for (int k = 1; k < 30; ++k) {
    term = term.mul(mu).div(static_cast<double>(k));
    cdf = cdf.add(term);
    count = count.add(u.gt(cdf).to(f64));
  }
  const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
  const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
  const auto mesh = ipm::mesh(-2.0, 14.0, 160);
  const auto k = vr::kernel(vr::fit(data), mesh);
  const auto columns = pluss::make_series({40, 70, 100, 130}).to(pluss::ScalarType::Int64);
  out.writeln("sizes     =", mesh.nodes.index({columns}).items<double>());
  out.writeln("P columns =", k.survival_growth.sum(-2, false).index({columns}).items<double>());
  out.writeln("true s    =", mesh.nodes.index({columns}).mul(0.7).sub(3.0).sigmoid().items<double>());
}
```

Output

```text
sizes     = [2.0500, 5.0500, 8.0500, 11.0500]
P columns = [0.1607, 0.6284, 0.9372, 0.9925]
true s    = [0.1729, 0.6306, 0.9331, 0.9913]
```
<!-- /example -->

### Example 2

The fecundity part is a column times a row: all columns of `F` have the same shape, the recruit density, scaled by the fitted fecundity at that size.

<!-- example: natsci/reference/vital_rates/kernel_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 3000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 3000;
  const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
  const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
  const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
  const auto mu = z.mul(0.35).sub(1.5).exp();
  const auto u = pluss::series::rand({n}, f64, 4);
  auto term = mu.neg().exp();
  auto cdf = term;
  auto count = u.gt(cdf).to(f64);
  for (int k = 1; k < 30; ++k) {
    term = term.mul(mu).div(static_cast<double>(k));
    cdf = cdf.add(term);
    count = count.add(u.gt(cdf).to(f64));
  }
  const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
  const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
  const auto mesh = ipm::mesh(-2.0, 14.0, 160);
  const auto k = vr::kernel(vr::fit(data), mesh);
  const auto columns = pluss::make_series({70, 100, 130}).to(pluss::ScalarType::Int64);
  const auto recruit_mode = k.fecundity.select(1, 100).argmax().item<int64_t>();
  out.writeln("recruit density peaks at size =", mesh.nodes.select(0, recruit_mode).item<double>(), " true 3");
  out.writeln("column sums of F =", k.fecundity.sum(-2, false).index({columns}).items<double>());
  out.writeln("true f           =", mesh.nodes.index({columns}).mul(0.35).sub(1.5).exp().items<double>());
}
```

Output

```text
recruit density peaks at size = 3.0500  true 3
column sums of F = [1.2924, 3.7031, 10.6106]
true f           = [1.3067, 3.7341, 10.6707]
```
<!-- /example -->

### Example 3

`total()` is `P + F`.

<!-- example: natsci/reference/vital_rates/kernel_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 3000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 3000;
  const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
  const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
  const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
  const auto mu = z.mul(0.35).sub(1.5).exp();
  const auto u = pluss::series::rand({n}, f64, 4);
  auto term = mu.neg().exp();
  auto cdf = term;
  auto count = u.gt(cdf).to(f64);
  for (int k = 1; k < 30; ++k) {
    term = term.mul(mu).div(static_cast<double>(k));
    cdf = cdf.add(term);
    count = count.add(u.gt(cdf).to(f64));
  }
  const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
  const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
  const auto mesh = ipm::mesh(-2.0, 14.0, 160);
  const auto k = vr::kernel(vr::fit(data), mesh);
  out.writeln("largest difference =", k.total().sub(k.survival_growth.add(k.fecundity)).abs().amax().item<double>());
  out.writeln("shape =", k.total().sizes());
}
```

Output

```text
largest difference = 0.0000
shape = [160, 160]
```
<!-- /example -->

## See Also

- [`vr::fit`](fit.md) makes the fit.
- [`vr::analyze`](analyze.md) goes from the fit to the growth rate in one call.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fit.html">
    <span class="label">Previous</span>
    <span class="title">fit</span>
  </a>
  <a class="next-link" href="analyze.html">
    <span class="label">Next</span>
    <span class="title">analyze</span>
  </a>
</div>
<!-- apiref:nav:end -->
