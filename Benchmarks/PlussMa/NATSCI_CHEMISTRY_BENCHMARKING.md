# Chemistry against numpy and scipy

The crystallization, rate-theory, polymer and surface routines of `pluss::subsp::natsci::chemistry`
checked against independent computations in numpy and scipy (closed forms, least-squares lines, one-dimensional and two-dimensional root finding), with the largest disagreement and the time of one call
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
env -u PLUSS_DEPS python3 PlussMa/benchmarks/natsci_chemistry_vs_scipy.py
```

The driver builds and runs `natsci_chemistry_bench.cpp` with `pluss`, which writes its inputs, results and timings to a work
folder (`--work`, default `/tmp/natsci_chemistry`); the Python side recomputes every result from the same inputs and prints the
two tables below. Times are medians in milliseconds of 7 calls after one warm-up call (3 for the binodal, 5 for numpy and scipy, 1 for the root-finding loops). Random inputs use a fixed seed (20261223).

Cases:
- The JMAK transformed fraction at 1e6 random times (k = 2e-3, n = 3), and the Avrami fit of 1e4 noisy curves of 20 points each; the reference is the least-squares line of ln(-ln(1 - X)) against ln t in numpy.
- The Eyring rate constant for 1e6 free energies (40 to 120 kJ/mol) and temperatures (250 to 450 K) with the exact SI constants, and the Eyring fit of 200 noisy rate constants; the reference is `numpy.polyfit` of ln(k / T) against 1 / T with its covariance.
- The Flory-Huggins binodal of 1e4 symmetric mixtures (chi from 2.1 to 4.5), against `scipy.optimize.brentq` on ln(p / (1 - p)) = chi (2 p - 1), and of 2000 mixtures with chains of 1 to 20 units on each side (chi from 1.2 to 3 times its critical value), against `scipy.optimize.fsolve` on the equal-slope and common-tangent equations of the free energy of mixing, started at the pluss compositions.
- Langmuir coverage and the BET loading at 1e6 points, and the BET fit of 1e4 noisy isotherms of 8 points; the reference is the least-squares line of x / (q (1 - x)) against x in numpy.

## Results

**Table 1. Accuracy: chemistry routines against independent computations**

| Case | Reference | Measure | Value |
|---|---|---|---|
| JMAK transformed fraction, 1e6 times, k = 2e-3, n = 3 | closed form 1 - exp(-k t^n) | max difference | 1.110e-16 |
| Avrami fit, 1e4 noisy curves of 20 points, exponent | least-squares line of ln(-ln(1 - X)) against ln t in numpy | max relative difference | 9.104e-16 |
| Avrami fit, 1e4 noisy curves of 20 points, constant | least-squares line of ln(-ln(1 - X)) against ln t in numpy | max relative difference | 7.213e-15 |
| Eyring rate constant, 1e6 states | closed form (k_B T / h) exp(-dG / R T) | max relative difference | 6.546e-16 |
| Eyring fit, 200 noisy rate constants, enthalpy and entropy | numpy.polyfit of ln(k / T) against 1 / T | max relative difference | 7.033e-16 |
| Eyring fit, 200 noisy rate constants, standard errors | numpy.polyfit covariance | max relative difference | 8.939e-14 |
| Flory-Huggins binodal, 1e4 symmetric mixtures, chi from 2.1 to 4.5 | scipy.optimize.brentq on ln(p / (1 - p)) = chi (2 p - 1) | max difference of the two compositions | 4.997e-13 |
| Flory-Huggins binodal, 2000 unequal mixtures | scipy.optimize.fsolve on the equal-slope and common-tangent equations, started at the pluss compositions | max distance the solver moves them | 6.661e-16 |
| Langmuir coverage, 1e6 pressures, K = 2 | closed form K p / (1 + K p) | max difference | 0.000e+00 |
| BET loading, 1e6 relative pressures and constants | closed form c x / ((1 - x)(1 - x + c x)) | max relative difference | 3.629e-16 |
| BET fit, 1e4 noisy isotherms of 8 points, monolayer | least-squares line of x / (q (1 - x)) against x in numpy | max relative difference | 6.389e-16 |
| BET fit, 1e4 noisy isotherms of 8 points, constant | least-squares line of x / (q (1 - x)) against x in numpy | max relative difference | 2.153e-14 |
| BET fit, 1e4 noisy isotherms of 8 points, R squared | numpy | max difference | 1.110e-16 |

**Table 2. Performance: median time of one call, milliseconds**

| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |
|---|---|---|---|---|
| JMAK transformed fraction, 1e6 times | numpy closed form | 11.78 | 3.65 | 3.23 |
| Avrami fit, 1e4 curves of 20 points | numpy line fit over the rows | 3.44 | 2.62 | 1.31 |
| Eyring rate constant, 1e6 states | numpy closed form | 6.14 | 2.86 | 2.15 |
| Eyring fit, 200 rate constants | numpy.polyfit | 0.04 | 0.44 | 0.08 |
| Flory-Huggins binodal, 1e4 symmetric mixtures | scipy.optimize.brentq, one mixture at a time | 125.00 | 245.21 | 0.51 |
| Langmuir coverage, 1e6 pressures | numpy closed form | 1.85 | 4.37 | 0.42 |
| BET loading, 1e6 relative pressures | numpy closed form | 4.13 | 2.22 | 1.86 |
| BET fit, 1e4 isotherms of 8 points | numpy line fit over the rows | 0.96 | 1.14 | 0.85 |

Table 1 shows agreement to rounding for every closed form and every least-squares fit (1e-16 to 1e-14). The symmetric binodal agrees with `brentq` to 5e-13. For mixtures of unequal chains the scipy solver, started at the pluss compositions, moves them by 7e-16 at most, so the answers are roots of the two equations to rounding. (A check of the residual of the equations directly is misleading in one corner: when a chain of 19 units meets a chain of 1 unit at chi near three times the critical value, the rich phase is pure to within 2e-8 and the logarithm of the remaining fraction loses its digits; the compositions themselves are still exact to rounding.)

Where pluss is slower than the reference, plainly:

- **Flory-Huggins binodal of 1e4 symmetric mixtures** (0.49 of scipy). The pluss solver follows a path of 24 stages with up to 40 Newton iterations at each, as Series operations over the whole batch, and every mixture takes as many iterations as the slowest one; the scipy reference solves each mixture on its own, 12 microseconds each. The batch is more robust across the critical region, the loop is cheaper per mixture when only a few mixtures are needed.
- **Langmuir coverage** (0.44 of numpy). Three elementwise operations over 1e6 numbers, 4.4 ms against 1.9 ms; the same pattern as the ideal-gas pressure of the physics report. We have not profiled the cause.
- **Eyring fit of 200 rate constants** (0.08 of numpy.polyfit). The problem is two numbers from 200 points: 0.04 ms for numpy, 0.44 ms for pluss, which is the per-operation cost of Series on tiny arrays; the pluss call also returns the standard errors of both parameters.
- **BET fit of 1e4 isotherms** (0.77) is within the factor of two that counts as a tie.

Faster than the reference: the JMAK fraction (3.2), the Eyring rate constant (2.2), the BET loading (1.9), the Avrami fit (1.2) and, for 2000 mixtures of unequal chains, 64 ms for the whole batch (no timing is given for the scipy reference, which was started at the answer and so would not measure a solve).

Raw data: [`natsci_chemistry_results.txt`](../../PlussMa/benchmarks/natsci_chemistry_results.txt).
