# Mechanics and quantum against numpy and scipy

The N-body, leapfrog, Hamiltonian-flow and symplectic routines of `pluss::subsp::natsci::physics::mechanics` and the Schrodinger, Lindblad, spectrum, partial-trace, entropy and fidelity routines of `pluss::subsp::natsci::physics::quantum`
checked against independent computations in numpy and scipy, with the largest disagreement and the time of one call
side by side. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-23 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1; CPU only |
| Python side | `cpp_env` python 3.12.9: numpy 2.4.3, scipy 1.17.1 |
| Load | Load average 2.3 to 3.3 on the 10 cores during the runs (background work of other sessions, no benchmark or build running beside). Treat ratios within a factor of two of 1 as ties. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
env -u PLUSS_DEPS python3 PlussMa/benchmarks/natsci_mechanics_quantum_vs_numpy.py
```

The driver builds and runs `natsci_mechanics_quantum_bench.cpp` with `pluss`, which writes its inputs, results and timings to a work
folder (`--work`, default `/tmp/natsci_mq`); the Python side recomputes every result from the same inputs and prints the
two tables below. Times are medians in milliseconds of 7 calls after one warm-up call (3 for the long loops, 5 for numpy, 3 for scipy integrations). Random inputs use a fixed seed (20261223).

Cases:
- Gravity and total energy of 1500 bodies (masses 0.5 to 2, G = 1, softening 0.05); the reference is the direct pairwise sum in numpy.
- Leapfrog for one period of an eccentric two-body orbit (equal masses, e = 0.6) in 8000 steps; the reference is scipy `DOP853` at relative tolerance 1e-13. The two methods differ in kind: leapfrog is a second-order fixed-step rule that keeps the energy bounded, `DOP853` is a high-order adaptive step.
- The Hamiltonian flow of a pendulum for 2e5 states by automatic differentiation; the reference is the closed form (p, -sin q).
- 100 symplectic steps of 0.05 for 2e4 pendulum states, against the exact flow integrated by `DOP853` at relative tolerance 1e-12, with the default derivative options and with `keep_graph` and `track_higher_order` off.
- Schrodinger evolution of a random 48-level Hermitian system at 40 times; the reference is `scipy.linalg.expm(-i H t)` applied to the state.
- Lindblad amplitude damping of a qubit (rate 0.5, 41 times to t = 8, 64 steps between two times); the references are the closed form and `DOP853` for the time.
- The spectrum of a random 200 x 200 Hermitian matrix against `numpy.linalg.eigh` (values and vectors, as `spectrum` returns both); the entropy of the reduced state of a random pure 12 x 12 state against numpy eigenvalues; the fidelity of two random mixed 16 x 16 states against `scipy.linalg.sqrtm`.

## Results

**Table 1. Accuracy: mechanics and quantum routines against independent computations**

| Case | Reference | Measure | Value |
|---|---|---|---|
| N-body gravity, 1500 bodies, softening 0.05 | numpy direct sum | max abs(a - a_ref) / max abs(a_ref) | 5.269e-16 |
| N-body energy, total, 1500 bodies | numpy direct sum | relative difference | 0.000e+00 |
| N-body energy, kinetic, 1500 bodies | numpy direct sum | relative difference | 0.000e+00 |
| N-body energy, potential, 1500 bodies | numpy direct sum | relative difference | 0.000e+00 |
| leapfrog, eccentric two-body orbit (e = 0.6), 8000 steps per period | scipy DOP853, rtol 1e-13 | max position difference after one period | 8.060e-06 |
| leapfrog, eccentric two-body orbit (e = 0.6), 8000 steps per period | scipy DOP853, rtol 1e-13 | max velocity difference after one period | 3.776e-05 |
| leapfrog, eccentric two-body orbit (e = 0.6), 8000 steps per period | energy at the start | relative energy change over one period | 1.332e-14 |
| Hamiltonian of a pendulum, 2e5 states | closed form | max difference of H | 8.882e-16 |
| Hamiltonian flow by automatic differentiation, 2e5 states | closed form (p, -sin q) | max difference of dq/dt | 0.000e+00 |
| Hamiltonian flow by automatic differentiation, 2e5 states | closed form (p, -sin q) | max difference of dp/dt | 3.331e-16 |
| symplectic step of a pendulum, 2e4 states, 100 steps of 0.05 | scipy DOP853, rtol 1e-12 (exact flow) | max abs(q - q_ref) | 5.867e-04 |
| symplectic step of a pendulum, 2e4 states, 100 steps of 0.05 | scipy DOP853, rtol 1e-12 (exact flow) | max abs(p - p_ref) | 4.618e-04 |
| symplectic step of a pendulum, 2e4 states, 100 steps of 0.05 | energy at the start | max abs(H - H0) | 6.203e-04 |
| symplectic step with keep_graph and track_higher_order off | the same steps with the defaults | max abs(q - q_default) | 0.000e+00 |
| Schrodinger evolution, 48 levels, 40 times | scipy.linalg.expm(-iHt) psi | max amplitude difference | 5.546e-15 |
| Schrodinger evolution, 48 levels, 40 times | the norm | max abs(norm - 1) | 7.550e-15 |
| Lindblad amplitude damping of a qubit, 41 times to t = 8 | closed form | max density-matrix difference | 1.213e-14 |
| Lindblad amplitude damping of a qubit, 41 times to t = 8 | the trace | max abs(trace - 1) | 7.994e-15 |
| spectrum of a 200 x 200 Hermitian matrix | numpy.linalg.eigh (values and vectors) | max eigenvalue difference | 3.020e-14 |
| partial trace of a pure 12 x 12 state | numpy M M^dagger | max difference of the reduced state | 2.777e-17 |
| entropy of the reduced state (bits) | numpy eigenvalues | absolute difference | 1.776e-15 |
| fidelity of two mixed 16 x 16 states | scipy.linalg.sqrtm, (tr sqrt(sqrt(a) b sqrt(a)))^2 | absolute difference | 3.997e-15 |

**Table 2. Performance: median time of one call, milliseconds**

| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |
|---|---|---|---|---|
| N-body gravity, 1500 bodies | numpy direct sum | 99.01 | 18.73 | 5.29 |
| N-body total energy, 1500 bodies | numpy direct sum | 45.68 | 13.77 | 3.32 |
| leapfrog, 8000 steps of a two-body orbit | scipy DOP853 (Python callback) | 8.10 | 181.29 | 0.04 |
| Hamiltonian value and flow, 2e5 states | numpy closed form (no differentiation) | 3.36 | 2.71 | 1.24 |
| symplectic step, 2e4 states x 100 steps | scipy DOP853 on all 4e4 equations | 138.96 | 77.03 | 1.80 |
| symplectic step, 2e4 states x 100 steps, keep_graph and track_higher_order off | scipy DOP853 on all 4e4 equations | 138.96 | 77.10 | 1.80 |
| Schrodinger evolution, 48 levels x 40 times | scipy.linalg.expm, one time at a time | 40.42 | 9.24 | 4.37 |
| Lindblad equation of a qubit, 41 times | scipy DOP853 (Python callback) | 2.85 | 0.31 | 9.13 |
| spectrum of a 200 x 200 Hermitian matrix | numpy.linalg.eigh (values and vectors) | 26.38 | 16.69 | 1.58 |
| partial trace and entropy of a 12 x 12 pure state | numpy | 0.49 | 0.10 | 4.96 |
| fidelity of two mixed 16 x 16 states | scipy.linalg.sqrtm | 0.14 | 0.18 | 0.76 |

Table 1 shows agreement to rounding (1e-14 to 1e-16) for the closed-form routines: gravity, energies, the Hamiltonian flow, the exact-exponential Schrodinger evolution, the spectrum, the reduced state, the entropy and the fidelity. The Lindblad solution agrees with the closed form to 9e-15. The two integrators that are not exact differ from the exact flow by the size their order predicts, and that is by design: leapfrog, second order with 8000 steps, differs from the high-order reference by 8e-6 in position after one period while its energy changes by 1.3e-14 (relative); the symplectic step, second order with a step of 0.05, differs by about 5e-4 and keeps the energy to 6e-4.

Where pluss is slower than the reference, plainly:

- **Leapfrog** (0.04 of scipy). It takes thousands of fixed steps (8000) on arrays of a few numbers, so every step is a handful of Series operations of about 1 microsecond each (a leapfrog step takes 22 microseconds, 36 before the repeated mass checks were dropped from the step: 0.03 became 0.04 of scipy), which is the per-operation cost of Series on tiny arrays; the scipy reference takes few adaptive steps and spends its time in Python callbacks over the same few numbers. Series is built for large arrays: with 1500 bodies the same call is faster than numpy (4.7 times for gravity).
- **Fidelity of 16 x 16 states** (0.76) is within the factor of two that counts as a tie.

Faster than the reference: the Lindblad equation of a qubit (9.1; it was 0.02 before the fixed-step RK4 of a constant generator was written as one propagator per step length, raised to the number of steps by squaring, so a span costs one product, with the same numbers as the four stages), the symplectic step of 2e4 states with the default options (1.8; it was 0.03 before a step on a state without derivative history ran without building one, and differentiating a state stopped marking the caller's series as tracked), Schrodinger evolution (4.4; it was 0.21 before the batch of matrix exponentials ran on the cores, with a complex product that skips the per-product NaN checks and a series that stops when a term is below rounding: 200 ms down to 9 ms, the same amplitudes to 6e-15), the spectrum of a 200 x 200 Hermitian matrix with its eigenvectors against `numpy.linalg.eigh` (1.6; the eigenvalues alone take less, and `entropy` and the unit-trace checks now ask for the eigenvalues alone), gravity (5.3), total energy (3.3), partial trace and entropy (5.0), Hamiltonian value and flow with differentiation against a closed form without it (1.3).

Raw data: [`natsci_mechanics_quantum_results.txt`](../../PlussMa/benchmarks/natsci_mechanics_quantum_results.txt).
