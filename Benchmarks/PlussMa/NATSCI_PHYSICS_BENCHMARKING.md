# Physics (thermodynamics and orbits) against numpy and scipy

The ideal-gas, NASA-polynomial, orbital-element, Kepler, propagation and Lambert routines of `pluss::subsp::natsci::physics`
checked against independent computations in numpy and scipy, with the largest disagreement and the time of one call printed
side by side. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-22 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1; CPU only |
| Python side | `cpp_env` python 3.12: numpy 2.4.3, scipy 1.17.1 |
| Load | Other sessions were using the machine (load average 48 during the final run). Treat ratios within a factor of two of 1 as ties and rerun on an idle machine before quoting a small difference. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
env -u PLUSS_DEPS python3 PlussMa/benchmarks/natsci_physics_vs_numpy.py
```

The driver builds and runs `natsci_physics_bench.cpp` with `pluss`, which writes its inputs, results and timings to a work
folder (`--work`, default `/tmp/natsci_physics`); the Python side recomputes every result from the same inputs and prints the
two tables below. Times are medians in milliseconds of 7 calls after one warm-up call (5 for numpy, 1 for the scipy
integration). Random inputs use a fixed seed (20261222).

Cases:
- Ideal gas pressure `n R T / V` for 1e6 states; the reference uses the CODATA gas constant.
- Seven-coefficient polynomials of nitrogen (heat capacity, enthalpy, entropy, Gibbs energy) at 1e6 temperatures from 300 K to 4500 K, across the 1000 K switch between the low and high sets; the reference evaluates the published formulas in numpy.
- Kepler's equation for 1e6 pairs of eccentricity (0 to 0.95) and mean anomaly; the reference is bisection to 2 pi / 2^40 followed by three Newton steps.
- Elements to state and state to elements for 1e5 orbits (axis 6800 to 45000 km, eccentricity 0.05 to 0.9, inclination 0.1 to 3 rad); the references are the textbook perifocal rotation and the angular-momentum and eccentricity-vector algorithm.
- Propagation of 500 orbits for 1000 to 20000 s; the reference integrates the two-body equations of motion with scipy `DOP853` at relative tolerance 1e-13, one orbit at a time. The two methods differ in kind (a closed-form universal-variable step against a numerical integration), so the time ratio compares ways of getting the same state, not equal algorithms.
- Lambert transfers between 1e5 random pairs of positions (radii 7000 to 40000 km, transfer angles 0.3 to 2.8 rad, out of plane by up to 0.6 rad). Neither numpy nor scipy has a Lambert routine, so each transfer is checked by flying its departure state to the flight time and comparing the end point and velocity with the transfer's own.

## Results

**Table 1. Accuracy: physics routines against independent computations**

| Case | Reference | Measure | Value |
|---|---|---|---|
| ideal gas pressure, 1e6 states | n R T / V with the CODATA constant | max relative difference | 0.000e+00 |
| NASA polynomials of N2, cp, 1e6 temperatures | numpy evaluation of the published formula | max relative difference | 1.134e-15 |
| NASA polynomials of N2, h, 1e6 temperatures | numpy evaluation of the published formula | max relative difference | 2.357e-14 |
| NASA polynomials of N2, s, 1e6 temperatures | numpy evaluation of the published formula | max relative difference | 6.409e-16 |
| NASA polynomials of N2, g, 1e6 temperatures | numpy evaluation of the published formula | max relative difference | 8.854e-16 |
| Kepler's equation, 1e6 cases, e up to 0.95 | numpy bisection then Newton | max |E - E_ref| | 1.066e-14 |
| Kepler's equation, 1e6 cases, e up to 0.95 | the equation itself | max |E - e sin E - M| | 1.776e-15 |
| elements to state, 1e5 orbits | textbook perifocal rotation in numpy | max position difference (m) | 2.166e-07 |
| elements to state, 1e5 orbits | textbook perifocal rotation in numpy | max velocity difference (m/s) | 2.042e-11 |
| state to elements, axis, 1e5 orbits | textbook vector algorithm in numpy | max difference | 3.955e-15 |
| state to elements, eccentricity, 1e5 orbits | textbook vector algorithm in numpy | max difference | 8.882e-16 |
| state to elements, inclination, 1e5 orbits | textbook vector algorithm in numpy | max difference | 0.000e+00 |
| state to elements, node, 1e5 orbits | textbook vector algorithm in numpy | max difference (rad) | 0.000e+00 |
| state to elements, periapsis angle, 1e5 orbits | textbook vector algorithm in numpy | max difference (rad) | 1.160e-11 |
| state to elements, true anomaly, 1e5 orbits | textbook vector algorithm in numpy | max difference (rad) | 5.580e-12 |
| propagation of 500 orbits, 1000 to 20000 s | scipy DOP853 integration, rtol 1e-13 | max position difference (m) | 3.684e-03 |
| propagation of 500 orbits, 1000 to 20000 s | scipy DOP853 integration, rtol 1e-13 | max velocity difference (m/s) | 3.245e-06 |
| Lambert transfers, 1e5 random | converged flag | share of transfers that converged | 1.000e+00 |
| Flying the departure states of 1e5 transfers | converged flag | share of propagations that converged | 1.000e+00 |
| Lambert transfers, 1e5 random (converged) | departure state flown to the target | max miss distance (m) | 1.168e-06 |
| Lambert transfers, 1e5 random (converged) | departure state flown to the target | max arrival velocity difference (m/s) | 7.591e-10 |

**Table 2. Performance: median time of one call, milliseconds**

| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |
|---|---|---|---|---|
| ideal gas pressure, 1e6 states | numpy | 2.45 | 12.86 | 0.19 |
| NASA polynomials of N2, 4 properties, 1e6 temperatures | numpy | 147.06 | 100.31 | 1.47 |
| Kepler's equation, 1e6 cases | numpy bisection then Newton | 790.01 | 271.15 | 2.91 |
| elements to state, 1e5 orbits | numpy | 19.20 | 19.29 | 1.00 |
| state to elements, 1e5 orbits | numpy | 20.42 | 88.44 | 0.23 |
| propagation of 500 orbits | scipy DOP853, one orbit at a time | 2316.75 | 3.95 | 585.86 |
| Lambert transfers, 1e5 | none (no comparable routine in numpy or scipy) | - | 275.37 | - |

Table 1 shows agreement to rounding for the closed-form routines and to about a millimetre for the propagation, where the
numerical reference itself carries the error (a millimetre in 1e7 m after thousands of steps). Table 2 shows the vectorised
Series routines level with or faster than numpy where the work is a long chain of transcendental operations (polynomials,
Kepler, propagation, Lambert), and slower where numpy performs one fused multiplication over contiguous arrays (ideal gas
pressure) or a short chain of small cross products (state to elements).

Raw data: [`natsci_physics_results.txt`](../../PlussMa/benchmarks/natsci_physics_results.txt).
