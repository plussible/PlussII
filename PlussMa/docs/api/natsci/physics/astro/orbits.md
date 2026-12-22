# Orbits

Two-body orbits: conversion between position and velocity and the classical orbital elements, the constants of the motion, the anomalies and Kepler's equation, exact propagation in time, and the transfer orbit between two positions (Lambert's problem).

```cpp
#include <pluss/ma.h>

namespace astro = pluss::subsp::natsci::physics::astro;
```

## Choosing a function

| Task | Function |
|---|---|
| Orbit state from a position and a velocity | [`astro::make_state`](orbits/make_state.md) |
| Orbital elements from the six values | [`astro::make_elem`](orbits/make_elem.md) |
| Elements from a state | [`astro::to_elem`](orbits/to_elem.md) |
| State from elements | [`astro::from_elem`](orbits/from_elem.md) |
| Angular momentum | [`astro::ang_mom`](orbits/ang_mom.md) |
| Specific energy | [`astro::energy`](orbits/energy.md) |
| Eccentricity vector | [`astro::ecc_vec`](orbits/ecc_vec.md) |
| Closest distance | [`astro::peri`](orbits/peri.md) |
| Farthest distance | [`astro::apo`](orbits/apo.md) |
| Period | [`astro::period`](orbits/period.md) |
| Mean motion | [`astro::mean_rate`](orbits/mean_rate.md) |
| Mean anomaly from the true anomaly | [`astro::to_mean`](orbits/to_mean.md) |
| True anomaly from the eccentric anomaly | [`astro::to_true`](orbits/to_true.md) |
| Solve Kepler's equation | [`astro::solve_mean`](orbits/solve_mean.md) |
| Move an orbit forward in time | [`astro::advance`](orbits/advance.md) |
| Transfer orbit between two positions | [`astro::lambert`](orbits/lambert.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

orbits/make_state
orbits/make_elem
orbits/to_elem
orbits/from_elem
orbits/ang_mom
orbits/energy
orbits/ecc_vec
orbits/peri
orbits/apo
orbits/period
orbits/mean_rate
orbits/to_mean
orbits/to_true
orbits/solve_mean
orbits/advance
orbits/lambert
```
<!-- apiref:toctree:end -->
