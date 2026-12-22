# `vr::analyze`

[Back to Vital rates to projection](../vital_rates.md)

The growth rate and stable size density of the fitted model.

## Signature

```cpp
ipm::Analysis vr::analyze(
    const vr::Fit& f,
    const ipm::Mesh& mesh);
```

## What It Does

Builds the kernel with [`vr::kernel`](kernel.md) and runs [`ipm::analyze`](../ipm/analyze.md) on its total: the dominant eigenvalue `lambda` is the asymptotic growth rate of the population per census interval, `w` the stable size density, `v` the reproductive value and the sensitivity and elasticity kernels show which transitions matter. Call it for one fit; call it on each resampled fit through [`vr::bootstrap_lambda`](bootstrap_lambda.md) for uncertainty.

## Parameters

`f`
: A fit from [`vr::fit`](fit.md).

`mesh`
: The mesh from [`ipm::mesh`](../ipm/mesh.md).

## Returns

`ipm::Analysis`, see [`ipm::analyze`](../ipm/analyze.md): `lambda`, `w`, `v`, `sensitivity`, `elasticity`, `converged`.

## Errors

None are raised; check `converged`.

## Practical Examples

### Example 1

The fitted growth rate against that of the true kernel built from the rates used to simulate the data.

<!-- example: natsci/reference/vital_rates/analyze_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 6000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 6000;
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
  const auto mesh = ipm::mesh(-2.0, 14.0, 200);
  const auto truth_kernel = [](const pluss::Series &zp, const pluss::Series &zc) {
    const auto survival = zc.mul(0.7).sub(3.0).sigmoid();
    const auto growth = ipm::gaussian_density(zp, zc.mul(0.8).add(1.0), pluss::make_series({0.6}));
    const auto fecundity = zc.mul(0.35).sub(1.5).exp();
    const auto recruit = ipm::gaussian_density(zp, pluss::make_series({3.0}), pluss::make_series({0.8}));
    return survival.mul(growth).add(fecundity.mul(recruit));
  };
  const auto fitted = vr::analyze(vr::fit(data), mesh);
  const auto exact = ipm::analyze(ipm::discretize(truth_kernel, mesh), mesh.h);
  out.writeln("fitted lambda =", fitted.lambda.item<double>(), " true lambda =", exact.lambda.item<double>(), " converged =", fitted.converged);
}
```

Output

```text
fitted lambda = 1.1043  true lambda = 1.1025  converged = true
```
<!-- /example -->

### Example 2

The stable size density: the mean size of the fitted population against the true one.

<!-- example: natsci/reference/vital_rates/analyze_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 6000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 6000;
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
  const auto mesh = ipm::mesh(-2.0, 14.0, 200);
  const auto truth_kernel = [](const pluss::Series &zp, const pluss::Series &zc) {
    const auto survival = zc.mul(0.7).sub(3.0).sigmoid();
    const auto growth = ipm::gaussian_density(zp, zc.mul(0.8).add(1.0), pluss::make_series({0.6}));
    const auto fecundity = zc.mul(0.35).sub(1.5).exp();
    const auto recruit = ipm::gaussian_density(zp, pluss::make_series({3.0}), pluss::make_series({0.8}));
    return survival.mul(growth).add(fecundity.mul(recruit));
  };
  const auto fitted = vr::analyze(vr::fit(data), mesh);
  const auto exact = ipm::analyze(ipm::discretize(truth_kernel, mesh), mesh.h);
  out.writeln("mean stable size =", fitted.w.mul(mesh.nodes).sum().item<double>() * mesh.h, " true", exact.w.mul(mesh.nodes).sum().item<double>() * mesh.h);
  out.writeln("h sum w =", fitted.w.sum().item<double>() * mesh.h);
}
```

Output

```text
mean stable size = 3.3279  true 3.3057
h sum w = 1.0000
```
<!-- /example -->

### Example 3

A coarser mesh changes the answer little: `lambda` for 50, 100 and 200 cells.

<!-- example: natsci/reference/vital_rates/analyze_3.cpp -->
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
  const auto f = vr::fit(data);
  for (std::int64_t cells : {50, 100, 200})
    out.writeln("cells =", cells, " lambda =", vr::analyze(f, ipm::mesh(-2.0, 14.0, cells)).lambda.item<double>());
}
```

Output

```text
cells = 50  lambda = 1.0890
cells = 100  lambda = 1.0890
cells = 200  lambda = 1.0890
```
<!-- /example -->

## See Also

- [`vr::bootstrap_lambda`](bootstrap_lambda.md) gives the uncertainty of `lambda`.
- [`ipm::analyze`](../ipm/analyze.md) explains each result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kernel.html">
    <span class="label">Previous</span>
    <span class="title">kernel</span>
  </a>
  <a class="next-link" href="resample.html">
    <span class="label">Next</span>
    <span class="title">resample</span>
  </a>
</div>
<!-- apiref:nav:end -->
