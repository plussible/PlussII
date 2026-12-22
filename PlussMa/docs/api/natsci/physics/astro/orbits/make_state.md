# `astro::make_state`

[Back to Orbits](../orbits.md)

An orbit state from a position and a velocity.

## Signature

```cpp
astro::OrbitState astro::make_state(
    const common::SeriesQuantity<common::Length>& position,
    const common::SeriesQuantity<common::Speed>& velocity);
```

## What It Does

Bundles a position and a velocity, measured from the centre of the attracting body, into an orbit state. The last axis is the three components; leading axes are a batch of independent orbits, so one call describes a whole family of satellites. The state is the input of [`astro::to_elem`](to_elem.md), [`astro::advance`](advance.md) and the integrals [`astro::energy`](energy.md), [`astro::ang_mom`](ang_mom.md) and [`astro::ecc_vec`](ecc_vec.md).

`astro::OrbitState` with the accessors:

| Accessor | Type | Meaning |
|---|---|---|
| `position()` | `SeriesQuantity<Length>` | The position relative to the central body, shape `[..., 3]`. |
| `velocity()` | `SeriesQuantity<Speed>` | The velocity, the same shape. |
| `batch_shape()` | `std::vector<std::int64_t>` | The shape without the last axis of 3. |

## Parameters

`position`
: The position, shape `[..., 3]`, in metres.

`velocity`
: The velocity, the same shape and dtype, in m/s.

## Returns

An `astro::OrbitState`.

## Errors

Raises `pluss::Error` (message beginning `natsci::astro::`) when the last axis is not 3, the two shapes, dtypes or platforms differ, or a field is not a real floating series.

## Practical Examples

### Example 1

One satellite 7000 km from the centre of the Earth moving at 7.5 km/s sideways and 1 km/s along the axis.

<!-- example: natsci/reference/orbits/make_state_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto state = astro::make_state(length(pluss::make_series({7.0e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 7500.0, 1000.0})));
  out.writeln("position (m) =", flat(state.position().si_value()));
  out.writeln("velocity (m/s) =", flat(state.velocity().si_value()), " batch shape =", state.batch_shape());
}
```

Output

```text
position (m) = [7000000.0, 0.0, 0.0]
velocity (m/s) = [0.0, 7500.0, 1000.0]  batch shape = []
```
<!-- /example -->

### Example 2

A batch of three satellites at different heights in circular orbits: the batch shape is `[3]`.

<!-- example: natsci/reference/orbits/make_state_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto r = pluss::make_series({6800000.0, 0.0, 0.0, 7200000.0, 0.0, 0.0, 8000000.0, 0.0, 0.0}).reshape({3, 3});
  const auto v = pluss::make_series({0.0, 7660.0, 0.0, 0.0, 7440.0, 0.0, 0.0, 7060.0, 0.0}).reshape({3, 3});
  const auto state = astro::make_state(length(r), speed(v));
  out.writeln("batch shape =", state.batch_shape(), " speeds (m/s) =", state.velocity().si_value().norm(2.0, -1, false).items<double>());
}
```

Output

```text
batch shape = [3]  speeds (m/s) = [7660.0, 7440.0, 7060.0]
```
<!-- /example -->

### Example 3

A state on a grid, `[2, 2, 3]`: two rows of two satellites, all in one object.

<!-- example: natsci/reference/orbits/make_state_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto r = pluss::make_series({7.0e6, 0.0, 0.0, 7.1e6, 0.0, 0.0, 7.2e6, 0.0, 0.0, 7.3e6, 0.0, 0.0}).reshape({2, 2, 3});
  const auto v = pluss::make_series({0.0, 7.5e3, 0.0, 0.0, 7.4e3, 0.0, 0.0, 7.3e3, 0.0, 0.0, 7.2e3, 0.0}).reshape({2, 2, 3});
  const auto state = astro::make_state(length(r), speed(v));
  out.writeln("batch shape =", state.batch_shape());
}
```

Output

```text
batch shape = [2, 2]
```
<!-- /example -->

### Example 4

A position with two components, and a position and velocity of different shapes, are rejected.

<!-- example: natsci/reference/orbits/make_state_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  try {
    astro::make_state(length(pluss::make_series({7.0e6, 0.0})), speed(pluss::make_series({0.0, 7.5e3})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    astro::make_state(length(pluss::make_series({7.0e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 7.5e3, 0.0, 0.0, 7.5e3, 0.0}).reshape({2, 3})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci::astro::make_state: position must have shape [..., 3]
natsci::astro::make_state: position and velocity shapes must match
```
<!-- /example -->

## See Also

- [`astro::from_elem`](from_elem.md) builds a state from orbital elements.
- [`astro::make_elem`](make_elem.md) builds the elements directly.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="make_elem.html">
    <span class="label">Next</span>
    <span class="title">make_elem</span>
  </a>
</div>
<!-- apiref:nav:end -->
