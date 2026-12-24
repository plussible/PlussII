# Biology against numpy and scipy

Population growth, delayed growth, enzyme progress-curve fitting and flux balance of `pluss::subsp::natsci::biology`
checked against independent computations in numpy and scipy (closed forms, the Lambert W function, nonlinear least squares and the HiGHS linear-program solver), with the largest disagreement and the time of one call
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
env -u PLUSS_DEPS python3 PlussMa/benchmarks/natsci_biology_vs_scipy.py
```

The driver builds and runs `natsci_biology_bench.cpp` with `pluss`, which writes its inputs, results and timings to a work
folder (`--work`, default `/tmp/natsci_biology`); the Python side recomputes every result from the same inputs and prints the
two tables below. Times are medians in milliseconds of 7 calls after one warm-up call (3 for the fit and the flux balance, 5 for numpy and scipy). Random inputs use a fixed seed (20261223).

Cases:
- Logistic and Gompertz growth (rate 0.7, capacity 10) at 1e6 random times and starting sizes; the references are the closed forms.
- The rightmost root of lambda + a + b e^(-lambda tau) = 0 for 1e5 random triples (a from -0.5 to 1, b from 0.1 to 2, tau from 0.2 to 3); the reference is the principal branch of `scipy.special.lambertw`, and the residual of the equation itself is checked. The critical delay of Hutchinson's equation is checked against pi / (2 r).
- A progress-curve fit of an enzyme (Vmax = 2, Km = 5): four starting concentrations, ten times each, noise 0.02; the reference is `scipy.optimize.least_squares` on the Lambert W form of the integrated equation, started from the same guess, and the covariance from its Jacobian.
- Flux balance of 20 random feasible networks of 40 metabolites and 80 reactions with random objectives; the reference is `scipy.optimize.linprog` (HiGHS).

## Results

**Table 1. Accuracy: biology routines against independent computations**

| Case | Reference | Measure | Value |
|---|---|---|---|
| logistic growth, 1e6 times | closed form N0 K e^(rt) / (K + N0 (e^(rt) - 1)) | max relative difference | 6.041e-16 |
| Gompertz growth, 1e6 times | closed form K exp(ln(N0 / K) e^(-rt)) | max relative difference | 1.398e-15 |
| rightmost root of lambda + a + b e^(-lambda tau), 1e5 triples | scipy.special.lambertw, principal branch | max difference of the real part | 1.954e-14 |
| rightmost root of lambda + a + b e^(-lambda tau), 1e5 triples | scipy.special.lambertw, principal branch | max difference of the imaginary part | 1.302e-13 |
| rightmost root of lambda + a + b e^(-lambda tau), 1e5 triples | the characteristic equation | max abs of the residual | 3.580e-15 |
| Hutchinson critical delay, 5 growth rates | closed form pi / (2 r) | max relative difference | 0.000e+00 |
| integrated Michaelis-Menten curves, 4 x 10 points | Lambert W closed form with Vmax = 2, Km = 5 | max difference | 3.553e-15 |
| progress-curve fit, 4 curves x 10 points, noise 0.02 | scipy.optimize.least_squares from the same start | max difference of the fitted Vmax and Km | 4.338e-08 |
| progress-curve fit, standard errors | (J^T J)^-1 s^2 from the scipy solution | max relative difference | 1.930e-06 |
| flux balance, 20 random networks of 40 metabolites x 80 reactions | scipy.optimize.linprog (HiGHS) | max relative difference of the objective | 3.364e-15 |

**Table 2. Performance: median time of one call, milliseconds**

| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |
|---|---|---|---|---|
| logistic growth, 1e6 times | numpy closed form | 9.24 | 3.98 | 2.32 |
| Gompertz growth, 1e6 times | numpy closed form | 11.48 | 6.43 | 1.79 |
| rightmost root, 1e5 triples | scipy.special.lambertw | 38.60 | 130.30 | 0.30 |
| progress-curve fit, 4 x 10 points | scipy.optimize.least_squares | 1.25 | 1.80 | 0.70 |
| flux balance, 20 random networks of 40 x 80 | scipy.optimize.linprog (HiGHS) | 34.57 | 80.11 | 0.43 |
| flux balance, 20 random networks of 40 x 80, one network per core (parfor) | scipy.optimize.linprog (HiGHS), one core | 34.57 | 30.47 | 1.13 |

Table 1 shows agreement to rounding for the closed forms, the Lambert W roots (2e-14) and the flux-balance objectives (3e-15). The fit and the scipy solver stop at their own tolerances, so the fitted parameters differ by 3e-8 and the standard errors by 2e-6 relative: both are converged answers to the same least-squares problem.

**A disagreement found by this report, and fixed.** The first run disagreed with scipy on 193 of the 1e5 triples: `rightmost_root` (and `lambert_w0_complex`, which it uses) returned NaN for 60 of them and wrong values for the rest, all with the argument -b tau e^(a tau) below about -58. The continuation from 0 that finds the root can move its Newton iteration by about one unit per step, which holds up to a modulus near 0.9 times the number of path steps (64), so beyond that the iteration left the branch. Arguments of modulus above 30 now follow the path only to modulus 30 and then start from the asymptotic expansion of W0; `NatSci/biology/population/test/delay_test.cpp` checks the residual at arguments from -1e6 to 400 and the triple that gave NaN. Table 1 is the run after the fix.

Where pluss is slower than the reference, plainly:

- **Rightmost root of 1e5 triples** (0.29 of scipy; 0.07 before the batch was cut into blocks of 4096 numbers that run side by side on the cores, which made it 4.1 times faster with the same values). `scipy.special.lambertw` is a compiled scalar routine; the pluss root follows a path of 64 steps with five Newton iterations each, then polishes, and every iteration is a set of Series operations over the whole batch of complex numbers, about 400 passes over the data. It is the price of a method that handles the whole batch, the branch cut and the branch point with the same code.
- **Progress-curve fit** (0.70 of scipy; 0.35 before, 0.08 before that). The first gain was the model taking all four curves in one call in place of a loop over them, and the Lambert W iteration stopping once no lane moved by more than the rounding of its equation, in place of 40 fixed passes. The second came from the confidence intervals: the Student t quantile was found by bisection on the distribution function (1.6 ms, nearly half of the call) and now comes from the inverse distribution function (0.07 ms, the same value to 1e-11, and exact at the extremes where the bisection range ended); the fitter also no longer computes its first Jacobian twice. The problem is 40 numbers: scipy needs 1.3 ms and pluss 1.8 ms, and the pluss call also returns the confidence intervals and the convergence flag. What is left is the per-operation cost of Series on tiny arrays over the five iterations of the fit (1.6 ms in the fitter, about 70 small operations and two model calls per iteration).
- **Flux balance of 40 x 80 networks, one after another** (0.43 of scipy). HiGHS is a mature compiled solver; the objective values agree to rounding, so the difference is time only. Twenty independent networks are twenty independent solves, so with `pluss::tils::parfor` one network runs on each core: 30 ms against 35 ms for scipy on one core (1.13), with the same objectives. Table 2 lists both rows; the parallel row uses all the cores, the scipy row one.

Faster than the reference: logistic growth (2.0) and Gompertz growth (1.7) on 1e6 points.

Raw data: [`natsci_biology_results.txt`](../../PlussMa/benchmarks/natsci_biology_results.txt).
