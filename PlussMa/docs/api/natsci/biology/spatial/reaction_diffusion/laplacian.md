# `sp::laplacian`

[Back to Reaction-diffusion](../reaction_diffusion.md)

The second-order Laplacian of a field on a grid.

## Signature

```cpp
pluss::Series sp::laplacian(
    const pluss::Series& u,
    const sp::Grid& g);
```

## What It Does

The sum over the spatial axes of the second-order central difference `(u[i+1] - 2 u[i] + u[i-1]) / h^2`. At the ends a ghost cell is added one cell outside the domain, with a value chosen so that the boundary condition holds exactly halfway between the ghost and the first real cell: for a Neumann condition with outward derivative `B` the ghost is `u_edge + B h`, for a Dirichlet value `A` it is `2 A - u_edge`, and for a periodic axis the opposite end wraps around. The spatial axes are the trailing axes of `u`, as many as the grid has; everything in front, such as the species axis and lanes, is untouched.

## Parameters

`u`
: The field on the cell centres, `[..., n_1 (, n_2 (, n_3))]`.

`g`
: The grid from [`sp::box`](box.md).

## Returns

A `Series` shaped like `u`.

## Errors

None are raised.

## Practical Examples

### Example 1

A periodic sine wave `sin(2 pi x / L)` is an eigenvector of the discrete operator, with eigenvalue `-(4 / h^2) sin^2(k h / 2)`, close to the continuous `-k^2`.

<!-- example: natsci/reference/reaction_diffusion/laplacian_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 64;
  const double length = 2.0, pi = std::acos(-1.0);
  const auto g = sp::box({n}, {length}, sp::Boundary::Periodic);
  const double h = g.axes[0].spacing(), k = 2.0 * pi / length;
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto u = x.mul(k).sin();
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * k * h), 2);
  out.writeln("largest |lap u - eigenvalue u| =", sp::laplacian(u, g).sub(u.mul(eigenvalue)).abs().amax().item<double>());
  out.print_defaults(PrintOptions{}.fixed(5));
  out.writeln("discrete eigenvalue =", eigenvalue, " continuous -k^2 =", -k * k);
}
```

Output

```text
largest |lap u - eigenvalue u| = 8.95e-13
discrete eigenvalue = -9.86168  continuous -k^2 = -9.86960
```
<!-- /example -->

### Example 2

No-flux ends: `cos(pi x / L)` has zero slope at both ends and is an eigenvector with eigenvalue `-(4 / h^2) sin^2(pi h / 2L)`. With Dirichlet ends at 0, `sin(pi x / L)` is, with the same eigenvalue.

<!-- example: natsci/reference/reaction_diffusion/laplacian_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 64;
  const double length = 2.0, pi = std::acos(-1.0);
  const auto neumann = sp::box({n}, {length});
  const auto dirichlet = sp::box({n}, {length}, sp::Boundary::Dirichlet);
  const double h = neumann.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * pi * h / length), 2);
  const auto c = x.mul(pi / length).cos(), s = x.mul(pi / length).sin();
  out.writeln("Neumann:   largest error =", sp::laplacian(c, neumann).sub(c.mul(eigenvalue)).abs().amax().item<double>());
  out.writeln("Dirichlet: largest error =", sp::laplacian(s, dirichlet).sub(s.mul(eigenvalue)).abs().amax().item<double>());
}
```

Output

```text
Neumann:   largest error = 4.86e-13
Dirichlet: largest error = 6.12e-13
```
<!-- /example -->

### Example 3

Two dimensions with lanes: three amplitudes of the periodic pattern `sin(2 pi x / Lx) sin(2 pi y / Ly)` on a `20 x 30` grid, a state of shape `[3, 20, 30]`. The two directions add their eigenvalues.

<!-- example: natsci/reference/reaction_diffusion/laplacian_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double lx = 2.0, ly = 3.0, pi = std::acos(-1.0);
  const auto g = sp::box({20, 30}, {lx, ly}, sp::Boundary::Periodic);
  const double hx = g.axes[0].spacing(), hy = g.axes[1].spacing(), kx = 2.0 * pi / lx, ky = 2.0 * pi / ly;
  const auto x = pluss::series::arange(0, 20, 1, pluss::ScalarType::Float64).add(0.5).mul(hx).unsqueeze(-1);
  const auto y = pluss::series::arange(0, 30, 1, pluss::ScalarType::Float64).add(0.5).mul(hy).unsqueeze(0);
  const auto amplitude = pluss::make_series({1.0, 2.0, 5.0}).reshape({3, 1, 1});
  const auto u = x.mul(kx).sin().mul(y.mul(ky).sin()).unsqueeze(0).mul(amplitude);
  const double eigenvalue = -4.0 / (hx * hx) * std::pow(std::sin(0.5 * kx * hx), 2) - 4.0 / (hy * hy) * std::pow(std::sin(0.5 * ky * hy), 2);
  const auto lap = sp::laplacian(u, g);
  out.writeln("shape =", lap.sizes());
  out.writeln("largest error =", lap.sub(u.mul(eigenvalue)).abs().amax().item<double>());
}
```

Output

```text
shape = [3, 20, 30]
largest error = 6.84e-13
```
<!-- /example -->

### Example 4

Prescribed fluxes: the linear profile `3 x + 1` has zero Laplacian, but with the default no-flux ends the end cells see a kink. Setting the outward derivatives to `-3` and `+3` removes it.

<!-- example: natsci/reference/reaction_diffusion/laplacian_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 20;
  auto g = sp::box({n}, {1.0});
  const double h = g.axes[0].spacing();
  const auto u = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(3.0 * h).add(1.0);
  out.writeln("no-flux ends, largest |lap u| =", sp::laplacian(u, g).abs().amax().item<double>());
  g.axes[0].lower_value = -3.0;
  g.axes[0].upper_value = 3.0;
  out.writeln("fluxes -3 and 3, largest |lap u| =", sp::laplacian(u, g).abs().amax().item<double>());
}
```

Output

```text
no-flux ends, largest |lap u| = 6.00e+01
fluxes -3 and 3, largest |lap u| = 3.55e-13
```
<!-- /example -->

## See Also

- [`sp::box`](box.md) builds the grid.
- [`sp::integrate`](integrate.md) steps the diffusion equation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="box.html">
    <span class="label">Previous</span>
    <span class="title">box</span>
  </a>
  <a class="next-link" href="integrate.html">
    <span class="label">Next</span>
    <span class="title">integrate</span>
  </a>
</div>
<!-- apiref:nav:end -->
