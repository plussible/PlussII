# `com::random_community`

[Back to Community ecology](../community.md)

Random community matrices with set interaction strength, connectance and pair correlation.

## Signature

```cpp
pluss::Series com::random_community(
    std::int64_t species,
    std::int64_t lanes,
    double sigma,
    double connectance,
    double tau,
    double d,
    std::uint64_t seed = 0);
```

## What It Does

Builds the random matrices of May's stability argument, in the form of Allesina and Tang: `-d` on the diagonal; each pair `(i, j)` is linked with probability `connectance`, and a linked pair has entries `M_ij` and `M_ji` that are normal with variance `sigma^2` and correlation `tau`. For many species the eigenvalues fill an ellipse centred at `-d` with real semi-axis `sigma sqrt(S C)(1 + tau)`, so the community is stable when that is below `d`. Use it to test stability claims for given interaction structures, from predator-prey (`tau < 0`) to mutualism or competition (`tau > 0`).

## Parameters

`species`
: Number of species `S`, at least 2.

`lanes`
: Number of independent communities, at least 1.

`sigma`
: Standard deviation of the interaction strengths, zero or more. Raising it destabilises.

`connectance`
: Probability that a pair interacts, in `(0, 1]`.

`tau`
: Correlation between `M_ij` and `M_ji`, in `[-1, 1]`. Negative values (predator-prey) stabilise, positive ones destabilise.

`d`
: Self-regulation: the diagonal is `-d`. Raising it stabilises.

`seed`
: Random seed; 0 draws a fresh one, a fixed value repeats the matrices.

## Returns

A Float64 `Series` of shape `[lanes, species, species]`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) for fewer than two species, no lanes, negative `sigma`, `connectance` outside `(0, 1]`, or `|tau| > 1`.

## Practical Examples

### Example 1

A small community of four species: the diagonal is `-d` and the zero pattern is symmetric.

<!-- example: natsci/reference/community/random_community_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto m = com::random_community(4, 1, 0.5, 1.0, 0.0, 1.0, 7);
  out.writeln("shape =", m.sizes());
  for (int i = 0; i < 4; ++i)
    out.writeln(m.select(0, 0).select(0, i).items<double>());
}
```

Output

```text
shape = [1, 4, 4]
[-1.000, -0.317, -0.420, -0.097]
[0.615, -1.000, -0.095, 0.120]
[0.212, -0.845, -1.000, -0.483]
[0.005, 0.085, 0.279, -1.000]
```
<!-- /example -->

### Example 2

The statistics of a large community: connectance, interaction variance and pair correlation match the arguments.

<!-- example: natsci/reference/community/random_community_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const std::int64_t s = 200;
  const double sigma = 0.3, connectance = 0.4, tau = -0.6, d = 1.0;
  const auto m = com::random_community(s, 4, sigma, connectance, tau, d, 3);
  const auto eye = pluss::series::eye(s, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  const auto off = m.add(eye.mul(d));
  const auto linked = off.ne(0.0).to(pluss::ScalarType::Float64);
  const double pairs = static_cast<double>(s * (s - 1));
  out.writeln("diagonal          =", m.select(0, 0).select(0, 0).select(0, 0).item<double>());
  out.writeln("connectance       =", linked.sum().item<double>() / (4.0 * pairs), " set", connectance);
  out.writeln("variance of links =", off.square().sum().item<double>() / linked.sum().item<double>(), " set", sigma * sigma);
  out.writeln("correlation       =", off.mul(off.transpose(-1, -2)).sum().item<double>() / (linked.sum().item<double>() * sigma * sigma), " set", tau);
}
```

Output

```text
diagonal          = -1.000
connectance       = 0.398  set 0.400
variance of links = 0.090  set 0.090
correlation       = -0.602  set -0.600
```
<!-- /example -->

### Example 3

Stability against the elliptic-law prediction `sigma sqrt(S C)(1 + tau) - d`: three correlations at 100 species, 20 communities each, with the mean abscissa of each batch.

<!-- example: natsci/reference/community/random_community_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const std::int64_t s = 100;
  const double sigma = 0.15, connectance = 0.5, d = 1.0;
  for (double tau : {-0.64, 0.0, 0.64}) {
    const auto m = com::random_community(s, 20, sigma, connectance, tau, d, 5);
    out.writeln("tau =", tau, " mean abscissa =", com::spectral_abscissa(m).mean().item<double>(), " prediction", sigma * std::sqrt(s * connectance) * (1.0 + tau) - d);
  }
}
```

Output

```text
tau = -0.640  mean abscissa = -0.621  prediction -0.618
tau = 0.000  mean abscissa = 0.048  prediction 0.061
tau = 0.640  mean abscissa = 0.713  prediction 0.739
```
<!-- /example -->

### Example 4

Invalid input is reported as `pluss::Error`: a connectance of zero.

<!-- example: natsci/reference/community/random_community_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    com::random_community(10, 1, 0.3, 0.0, 0.0, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: random_community: connectance must lie in (0, 1]
```
<!-- /example -->

## See Also

- [`com::spectral_abscissa`](spectral_abscissa.md) measures the stability of each matrix.
- [`com::invasion_growth_rate`](invasion_growth_rate.md) adds Lotka-Volterra dynamics on a community matrix.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="spectral_abscissa.html">
    <span class="label">Previous</span>
    <span class="title">spectral_abscissa</span>
  </a>
  <a class="next-link" href="invasion_growth_rate.html">
    <span class="label">Next</span>
    <span class="title">invasion_growth_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
