# `ch::make`

[Back to Chain dynamics](../chain.md)

Define a planar open chain of rigid links with revolute joints.

## Signature

```cpp
ch::Chain ch::make(
    const pluss::Series& mass,
    const pluss::Series& length,
    const pluss::Series& com,
    const pluss::Series& inertia,
    double gravity = 9.80665);
```

## What It Does

A limb is modelled as `n` rigid links in series, each joined to the previous one by a revolute joint, with the first joint fixed at the origin of a vertical plane and gravity along `-y`. Joint angles `q_i` are relative (anatomical): the absolute orientation of link `i` is `q_1 + ... + q_i`, measured counter-clockwise from `+x`. A chain from this call is the first argument of every other function of this page set.

## Parameters

`mass`
: Link masses `[n]`, positive.

`length`
: Link lengths `[n]`, positive. Joint `i + 1` is at the distal end of link `i`.

`com`
: Distance from each proximal joint to the link's centre of mass, along the link, `[n]`.

`inertia`
: Moment of inertia about each centre of mass `[n]`, zero or more. A uniform rod has `m l^2 / 12`; a point mass has 0.

`gravity`
: Gravitational acceleration. Zero switches gravity off, which isolates the velocity terms in [`ch::bias_forces`](bias_forces.md).

## Returns

`ch::Chain` with fields:

| Field | Type | Meaning |
|---|---|---|
| `mass` | `Series` `[n]` | Link masses. |
| `length` | `Series` `[n]` | Link lengths. |
| `com` | `Series` `[n]` | Distance of each centre of mass from the proximal joint, along the link. |
| `inertia` | `Series` `[n]` | Moment of inertia of each link about its own centre of mass. |
| `gravity` | `double` | Gravitational acceleration, acting along `-y`. |

The call `links()` returns the number of links `n`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the four arrays are not one-dimensional of equal length, when a mass or length is not positive, or when an inertia is negative.

## Practical Examples

### Example 1

A uniform rod: the number of links and the stored parameters.

<!-- example: natsci/reference/chain/make_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // a uniform rod of 3 kg and 0.6 m: centre of mass at the middle, inertia m l^2 / 12 about it
  const auto mass = pluss::make_series({3.0}), length = pluss::make_series({0.6});
  const auto rod = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  out.writeln("links =", rod.links(), " gravity =", rod.gravity);
  out.writeln("com =", rod.com.items<double>(), " inertia =", rod.inertia.items<double>());
}
```

Output

```text
links = 1  gravity = 9.8066
com = [0.3000]  inertia = [0.0900]
```
<!-- /example -->

### Example 2

A two-link limb on the Moon: gravity is a parameter.

<!-- example: natsci/reference/chain/make_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0), 1.62);
  out.writeln("links =", limb.links(), " gravity =", limb.gravity);
  out.writeln("holding torque with the limb horizontal =", ch::inverse_dynamics(limb, pluss::make_series({0.0, 0.0}), pluss::make_series({0.0, 0.0}), pluss::make_series({0.0, 0.0})).items<double>());
}
```

Output

```text
links = 2  gravity = 1.6200
holding torque with the limb horizontal = [2.5110, 0.4860]
```
<!-- /example -->

### Example 3

Invalid chains are reported as `pluss::Error`: arrays of different lengths, and a negative mass.

<!-- example: natsci/reference/chain/make_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    ch::make(pluss::make_series({1.0, 2.0}), pluss::make_series({0.5}), pluss::make_series({0.25}), pluss::make_series({0.01}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    ch::make(pluss::make_series({-1.0}), pluss::make_series({0.5}), pluss::make_series({0.25}), pluss::make_series({0.01}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: chain::make: mass, length, com and inertia must be 1-D of equal length
natsci: chain::make: positive masses and lengths, non-negative inertias
```
<!-- /example -->

## See Also

- [`ch::inverse_dynamics`](inverse_dynamics.md) and [`ch::forward_dynamics`](forward_dynamics.md) use it.
- [`ch::forward_kinematics`](forward_kinematics.md) gives the geometry.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="inverse_dynamics.html">
    <span class="label">Next</span>
    <span class="title">inverse_dynamics</span>
  </a>
</div>
<!-- apiref:nav:end -->
