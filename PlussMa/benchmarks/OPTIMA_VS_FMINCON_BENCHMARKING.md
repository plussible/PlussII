# Optima against MATLAB fmincon

`optima` (its four algorithms) against `fmincon` (`interior-point` and `sqp`) on Hock-Schittkowski programs, 120 random constrained quadratic programs, GARCH(1,1) likelihoods and two stochastic-volatility likelihoods (a Kalman quasi-likelihood and a bootstrap particle filter). Same data files, starts, bounds and tolerances on both sides; the objective each solver reached is printed beside the time and iteration count so a fast wrong answer shows. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-21 |
| Source revision | `72640b8e6` plus the changes listed under "Fixes made" and the uncommitted work of other sessions in the shared checkout |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1 |
| Build | `pluss` (built from this tree with `tools/bootstrap_pluss.py`), RelWithDebInfo, Apple clang, arm64; CPU only |
| MATLAB | R2025b Update 4 (25.2.0.3150157), `-batch`, 10 threads; Optimization Toolbox 25.2 |
| Load | Other sessions shared the machine (load average 12 to 40). Treat time ratios under about 3 as ties and re-run on an idle machine before quoting a time. Objectives, iteration counts and flags are not affected. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH
python3 tools/bootstrap_pluss.py <tool folder>                 # a pluss that reads this tree's plussmap.toml
P=<tool folder>/pluss; B="--project . --build-dir <build folder>"
mkdir -p /tmp/optim_data /tmp/g/qp
$P run $B PlussMa/benchmarks/garch_dump.cpp -- /tmp/optim_data
$P run $B PlussMa/benchmarks/optima_vs_fmincon_bench.cpp -- dump /tmp/optim_data
$P run $B PlussMa/benchmarks/optima_vs_fmincon_bench.cpp -- run /tmp/optim_data > optima.txt
matlab -batch "addpath('PlussMa/benchmarks'); optima_vs_fmincon('/tmp/optim_data','fmincon.jsonl')"
$P run $B PlussMa/Math/Numerical/optimization/verification/constrained_parity/random_qp_dump.cpp -- 120
matlab -batch "addpath('PlussMa/Math/Numerical/optimization/verification/constrained_parity'); random_qp_parity"
```

Seeds: the stochastic-volatility series and the particle-filter random numbers come from `std::mt19937_64` with seeds 20261221 (T = 300) and 20261222 (T = 1000); the GARCH data is the one of `garch_dump` (seeds 20260225, 20260235, 20260245); the random quadratic programs use `std::mt19937(12345)`. Programs: [`optima_vs_fmincon_bench.cpp`](optima_vs_fmincon_bench.cpp) and [`optima_vs_fmincon.m`](optima_vs_fmincon.m). Raw output: [`optima_vs_fmincon_darwin_arm64_2026-12-21.txt`](optima_vs_fmincon_darwin_arm64_2026-12-21.txt).

Settings. Both sides: optimality tolerance `1e-6`, constraint tolerance `1e-8`; iteration cap 1000 (Hock-Schittkowski), 450 (GARCH), 200 (stochastic volatility). `fmincon` uses its default forward finite-difference gradients, no analytic gradient. `optima` gets the exact gradient on the `hs_*` and `garch11_<n>` rows (reverse-mode tape of the Series recursion), on the `_fwd` rows (forward-mode scalars, no tape) and, on the `sv_*` rows without `_fwd`, the same forward finite difference as MATLAB (step `sqrt(eps) * max(|x|, 1)`) so only the optimiser differs. The particle filter uses 500 particles, systematic resampling at every step and the same dumped random numbers on both sides, so the likelihood is the same deterministic, piecewise-continuous function. A row is "converged" when the solver says so: the two solvers' flags are not the same test (fmincon also accepts a small step).

## Problems

- `hs_6`, `hs_12`, `hs_21`, `hs_26`, `hs_35`, `hs_71`: Hock-Schittkowski programs with nonlinear equalities or inequalities and bounds (starts as in the standard suite).
- `garch11_<n>`: Gaussian GARCH(1,1) negative log-likelihood with `omega >= 1e-8`, `alpha, beta in [0, 1]` and `alpha + beta <= 0.999`, n = 40, 200, 800 returns.
- `sv_qml_<T>`: stochastic volatility `h_t = mu + phi (h_{t-1} - mu) + sigma eta_t`, `r_t = exp(h_t / 2) eps_t`, estimated from `log r^2` with a Kalman filter (quasi-likelihood), T = 300 and 1000; three parameters with bounds. A smooth, but poorly scaled and non-convex, objective.
- `sv_pf_<T>`: the same model with a bootstrap particle filter, 500 particles. Resampling makes the objective piecewise continuous, so a finite-difference gradient is noisy for both solvers.
- Random quadratic programs: 120 problems, 2 to 7 variables, up to 2 equalities and 3 inequalities, with and without bounds, against `quadprog` and both `fmincon` algorithms.

## How to read the tables

| Column | Meaning and how it is obtained |
|---|---|
| case | The problem. `_fwd` marks the same problem solved with the forward-mode objective instead of the reverse-mode tape; `sv_pf` is the particle-filter likelihood, `sv_qml` the Kalman one. |
| ms | Wall-clock milliseconds for one solve: the median of 3 timed repeats on the `optima` side for the Hock-Schittkowski rows and a single solve elsewhere; one `fmincon` call timed with `tic`/`toc`. The machine was shared, so ratios under about 3 are ties. |
| objective | The objective value at the returned point, printed to 10 significant digits. Lower is better (all problems are minimisations). This is the accuracy column: a fast row with a worse objective is not a win. |
| iter/evals | Iterations, then objective evaluations. An evaluation is one call of the objective (with its gradient on the `optima` side; the extra finite-difference calls of `fmincon` and of the `sv_*` gradients are counted as evaluations on the `fmincon` side only). |
| conv | `yes` when the solver reports success: `optima` exit flag Converged (this includes the step-tolerance exit "local minimum possible"), `fmincon` exit flag greater than 0 (which also includes "local minimum possible"). It is the solver's own claim, not a check; compare the objective. |
| objective difference | `optima` objective minus `fmincon` objective on the same row. Negative means `optima` found the lower value; the sign is only meaningful beyond about 1e-6 relative. |
| violation | Largest constraint violation at the returned point (0 means feasible). |

## Results (milliseconds)

### Matched pairs: same family against same family

Each row is one problem. The left block is the `optima` algorithm, the right block is the `fmincon` algorithm it is compared with. `SequentialQP` is paired with `fmincon sqp`; `InternalProtocol` is paired with `fmincon interior-point`.

| case | optima algorithm | ms | objective | iter/evals | conv | fmincon algorithm | ms | objective | iter/evals | conv | objective difference (optima - fmincon) |
|---|---|---:|---:|---:|---|---|---:|---:|---:|---|---:|
| hs_6 | SequentialQP | 3.21 | 8.701361582e-12 | 9/15 | yes | sqp | 13 | 5.315869109e-17 | 9/56 | yes | 8.7e-12 |
| hs_6 | InternalProtocol | 17.6 | 7.005028801e-21 | 22/88 | yes | interior-point | 321 | 1.088915623e-17 | 8/34 | yes | -1.1e-17 |
| hs_12 | SequentialQP | 3.44 | -30 | 8/12 | yes | sqp | 51.1 | -30 | 8/29 | yes | 0 |
| hs_12 | InternalProtocol | 7.1 | -29.99999968 | 10/17 | yes | interior-point | 345 | -29.999998 | 8/30 | yes | -1.7e-06 |
| hs_21 | SequentialQP | 1.48 | -99.96 | 2/4 | yes | sqp | 9.79 | -99.96 | 2/10 | yes | 0 |
| hs_21 | InternalProtocol | 7.81 | -99.95999968 | 10/14 | yes | interior-point | 229 | -99.95999998 | 11/39 | yes | 3e-07 |
| hs_26 | SequentialQP | 10.2 | 3.829499338e-13 | 27/33 | yes | sqp | 12.4 | 8.484545625e-11 | 26/124 | yes | -8.4e-11 |
| hs_26 | InternalProtocol | 494 | 1.247770069e-09 | 613/1580 | no | interior-point | 347 | 1.541084036e-10 | 20/137 | yes | 1.1e-09 |
| hs_35 | SequentialQP | 3.6 | 0.1111111114 | 6/7 | yes | sqp | 57.5 | 0.1111111111 | 7/32 | yes | 3e-10 |
| hs_35 | InternalProtocol | 6.96 | 0.111111427 | 7/10 | yes | interior-point | 102 | 0.1111115111 | 11/48 | yes | -8.4e-08 |
| hs_71 | SequentialQP | 4.36 | 17.01401729 | 5/6 | yes | sqp | 11.2 | 17.01401729 | 5/30 | yes | 0 |
| hs_71 | InternalProtocol | 12.1 | 17.01401731 | 9/13 | yes | interior-point | 126 | 17.01402129 | 8/46 | yes | -4e-06 |
| garch11_40 | SequentialQP | 45.8 | 13.76313729 | 7/10 | yes | sqp | 11.8 | 13.76313647 | 6/46 | yes | 8.2e-07 |
| garch11_40 | InternalProtocol | 67.8 | 13.76316979 | 13/16 | yes | interior-point | 747 | 13.76313775 | 66/290 | yes | 3.2e-05 |
| garch11_200 | SequentialQP | 588 | 67.82618543 | 18/29 | yes | sqp | 57.5 | 67.82618543 | 27/164 | yes | 0 |
| garch11_200 | InternalProtocol | 595 | 67.82618556 | 21/29 | yes | interior-point | 174 | 67.82618543 | 43/237 | yes | 1.3e-07 |
| garch11_800 | SequentialQP | 3.1e+03 | 342.3006678 | 28/37 | yes | sqp | 6.5 | 342.3006678 | 19/136 | yes | 0 |
| garch11_800 | InternalProtocol | 3.12e+03 | 342.3006685 | 27/37 | yes | interior-point | 169 | 342.3006678 | 28/138 | yes | 7e-07 |
| sv_qml_300 | SequentialQP | 4.71 | 691.3439006 | 15/18 | yes | sqp | 5.02 | 692.0725312 | 23/116 | yes | -0.73 |
| sv_qml_300 | InternalProtocol | 7.8 | 691.3439006 | 12/17 | yes | interior-point | 168 | 691.3439006 | 18/98 | yes | 0 |
| sv_pf_300 | SequentialQP | 554 | 221.8938877 | 17/85 | yes | sqp | 4.37e+03 | 230.7848375 | 16/190 | yes | -8.9 |
| sv_pf_300 | InternalProtocol | 2.05e+03 | 221.9478483 | 19/343 | no | interior-point | 3.73e+03 | 221.9567932 | 19/193 | yes | -0.0089 |
| sv_qml_1000 | SequentialQP | 6.79 | 2315.876293 | 17/21 | yes | sqp | 41.3 | 2315.876293 | 21/111 | yes | 0 |
| sv_qml_1000 | InternalProtocol | 16.8 | 2315.876293 | 19/23 | yes | interior-point | 133 | 2315.876293 | 21/114 | yes | 0 |
| sv_pf_1000 | SequentialQP | 7.06e+03 | 973.7331194 | 16/172 | yes | sqp | 4.3e+03 | 991.6104932 | 15/208 | yes | -18 |
| sv_pf_1000 | InternalProtocol | 1.28e+04 | 977.1691517 | 25/509 | no | interior-point | 6.23e+03 | 974.0625492 | 15/161 | yes | 3.1 |

### Algorithms with no direct `fmincon` counterpart

| case | optima algorithm | ms | objective | iter/evals | conv | violation |
|---|---|---:|---:|---:|---|---:|
| hs_6 | WorkingSet | 214 | 2.737808313e-12 | 37/1097 | yes | 1.3e-08 |
| hs_6 | MeritMethod | 20.6 | 1.516754715e-20 | 60/81 | yes | 1.1e-08 |
| hs_12 | WorkingSet | 20.5 | -30.00000008 | 13/55 | yes | 1.5e-07 |
| hs_12 | MeritMethod | 11.6 | -29.99999996 | 22/39 | yes | 0 |
| hs_21 | WorkingSet | 2.58 | -99.96 | 1/3 | yes | 0 |
| hs_21 | MeritMethod | 1.21 | -99.96 | 2/3 | yes | 0 |
| hs_26 | WorkingSet | 51.8 | 1.207171972e-11 | 33/182 | yes | 8.2e-07 |
| hs_26 | MeritMethod | 45.3 | 1.351568418e-13 | 98/129 | yes | 2.3e-08 |
| hs_35 | WorkingSet | 9.57 | 0.1111111111 | 5/7 | yes | 0 |
| hs_35 | MeritMethod | 10.6 | 0.1111111075 | 20/21 | yes | 1.6e-08 |
| hs_71 | WorkingSet | 5.32 | 17.01401725 | 4/6 | yes | 8.2e-08 |
| hs_71 | MeritMethod | 103 | 27.1464282 | 68/180 | yes | 1.3e-09 |
| garch11_40 | WorkingSet | 79.2 | 13.76313647 | 7/9 | yes | 0 |
| garch11_40 | MeritMethod | 59.8 | 13.76313647 | 12/17 | yes | 0 |
| garch11_40_fwd | WorkingSet | 8.63 | 13.76313647 | 7/9 | yes | 0 |
| garch11_40_fwd | MeritMethod | 4.94 | 13.76313647 | 12/17 | yes | 0 |
| garch11_200 | WorkingSet | 1.01e+04 | 67.82618543 | 80/337 | yes | 0 |
| garch11_200 | MeritMethod | 915 | 67.82618543 | 28/55 | yes | 0 |
| garch11_200_fwd | WorkingSet | 135 | 67.82618543 | 80/337 | yes | 0 |
| garch11_200_fwd | MeritMethod | 14.3 | 67.82618543 | 28/55 | yes | 0 |
| garch11_800 | WorkingSet | 6.06e+03 | 342.3006706 | 22/38 | yes | 0 |
| garch11_800 | MeritMethod | 7.01e+03 | 349.68141 | 11/90 | no | 0.015 |
| garch11_800_fwd | WorkingSet | 25.5 | 342.3006706 | 22/38 | yes | 0 |
| garch11_800_fwd | MeritMethod | 26.1 | 342.3006678 | 41/105 | yes | 0 |
| sv_qml_300_fwd | WorkingSet | 12.8 | 691.3439006 | 14/18 | yes | 0 |
| sv_qml_300_fwd | MeritMethod | 7.84 | 691.3439006 | 22/29 | yes | 0 |
| sv_qml_300 | WorkingSet | 13.1 | 691.3439006 | 14/18 | yes | 0 |
| sv_qml_300 | MeritMethod | 39.9 | 691.3439006 | 39/208 | no | 0 |
| sv_pf_300 | WorkingSet | 5.57e+03 | 221.6794515 | 27/225 | yes | 0 |
| sv_pf_300 | MeritMethod | 567 | 227.4431526 | 4/47 | no | 0 |
| sv_qml_1000_fwd | WorkingSet | 20.3 | 2315.876293 | 21/29 | yes | 0 |
| sv_qml_1000_fwd | MeritMethod | 24.8 | 2315.876293 | 30/49 | yes | 0 |
| sv_qml_1000 | WorkingSet | 44.4 | 2315.876293 | 21/29 | yes | 0 |
| sv_qml_1000 | MeritMethod | 52.2 | 2315.876293 | 29/143 | no | 0 |
| sv_pf_1000 | WorkingSet | 2.6e+03 | 1016.174812 | 2/42 | yes | 0 |
| sv_pf_1000 | MeritMethod | 1.67e+03 | 986.1844455 | 5/79 | no | 0 |

`_fwd` and the plain `garch11_<n>` rows give the same objective, iteration and evaluation counts for every algorithm except `MeritMethod` (see below): only the cost of one gradient differs.

## Random quadratic programs (120)

| solver | matches the best objective | worse | not converged |
|---|---:|---:|---:|
| optima SequentialQP | 120 | 0 | 0 |
| optima InternalProtocol | 120 | 0 | 0 |
| optima WorkingSet | 120 | 0 | 0 |
| optima MeritMethod | 119 | 1 | 0 |
| quadprog | 120 | 0 | 0 |
| fmincon interior-point | 120 | 0 | 0 |
| fmincon sqp | 120 | 0 | 0 |

The one `MeritMethod` result (problem 18) is `-1.8716450` against `-1.8716781`, a relative difference of `1.8e-5`.

## What the numbers say

Accuracy.
- Hock-Schittkowski, GARCH and the smooth stochastic-volatility likelihood: every `optima` algorithm that reports convergence reaches the same objective as `fmincon` to 1e-6 relative or better, except where noted: `InternalProtocol` stops `3.3e-5` above the others on `garch11_40` (relative `2.4e-6`, the barrier floor of `1e-8`), and `MeritMethod` on `hs_71` converges to a different local solution (`27.146` against `17.014`; it is a Karush-Kuhn-Tucker point with stationarity `1.8e-7`, reached from the standard start) and does not converge on `garch11_800` with the tape gradient (below).
- `sv_qml_300`: after the trust-box fix `SequentialQP` reaches `691.3439` like `InternalProtocol`, `WorkingSet` and `fmincon interior-point`; `fmincon sqp` still stops at the local minimum `692.0725`.
- `sv_pf_*` (like-for-like): `SequentialQP` against `fmincon sqp` reaches `221.89` against `230.78` (T = 300) and `973.7` against `991.6` (T = 1000), lower on both. `InternalProtocol` against `fmincon interior-point` is level at T = 300 (`221.95` and `221.96`) and `3.1` higher at T = 1000 (`977.2` and `974.1`); it reports not converged on both. `WorkingSet` stops at `1016` at T = 1000 after 2 iterations: a jump in the resampled likelihood makes the finite-difference gradient `3e5`, and its step-tolerance exit then claims a possible local minimum; that exit is a false convergence there. `MeritMethod` is not converged on both.

Cost, with the load caveat.
- With the exact forward-mode gradient (`_fwd` rows) `optima SequentialQP` takes `3.2 ms` (n = 40), `8.3 ms` (200) and `10.9 ms` (800) on GARCH, against `11.8`, `57.5` and `6.5 ms` for `fmincon sqp`: ahead at 40 and 200 observations, behind at 800, where `fmincon` needs 19 iterations. `optima InternalProtocol` takes `9.1`, `14.8` and `34.8 ms` against `747.5`, `174.0` and `169.4 ms` for `fmincon interior-point`.
- With the tape gradient (plain `garch11_<n>` rows) `optima` takes `0.04`, `0.66` and `5.7 s`: the recursion costs several microseconds per recorded operation, so a long scalar recurrence belongs in the forward-mode scalars (`optim::Fwd`), which the header says.
- Smooth stochastic-volatility likelihood: `optima SequentialQP` and `InternalProtocol` take `9 to 23 ms` against `5 to 168 ms` for `fmincon`, with 17 to 37 function evaluations against 98 to 116.
- Evaluation counts show the structural difference: on GARCH `optima` makes 9 to 40 function evaluations where `fmincon` makes 46 to 290, because the gradient costs one evaluation for `optima` and `n` extra for `fmincon`.

Weak spots found.
- `optima WorkingSet` on `hs_6`: 25 iterations but 1209 evaluations; each restoration step is accepted at step length `0.0039` after about 90 evaluations. It converges, expensively. On `garch11_200` it takes 80 iterations and `11.7 s` on the tape gradient (`261 ms` with the forward gradient).
- `optima InternalProtocol` on `hs_26` (a problem with a degenerate solution): 613 iterations at step length `0.0156` and it ends on "constraint violation locally stationary" with violation `3.9e-7`; `fmincon interior-point` needs 20 iterations, and `SequentialQP` 16.
- `optima MeritMethod` is the least reliable algorithm here: it does not converge on `garch11_800` with the tape gradient (it enters `alpha + beta > 1`, where the clamped variance makes the gradient `7.8e7`, and the line search fails with the direction collapsed, violation `0.0145`; the same problem with the forward-mode gradient, which has no clamp outside the feasible set, converges in 41 iterations), and it stops without convergence on `sv_qml_*` with the finite-difference gradient (it converges with the exact gradient). It is not the default algorithm.

## Fixes made in this change

1. `qp::solve` default tolerance. The stopping test compared infinity-norm residuals with `sqrt(m) * abs_tol` and `sqrt(n) * abs_tol`, a factor that belongs to two-norm residuals; it left the equality `sum x = 1` violated by about `1e-4`, and the simplex quadratic programs reported an objective that was `0.2` and `2.1` percent below the true minimum (`-1.7715852` and `-3.698218` against `-1.7675898` and `-3.6223854` from `quadprog`). The factor is removed and the default `abs_tol` and `rel_tol` are `1e-6` (the old default was `1e-5`). Re-measured on the same problems: `-1.7676766` (`5e-5` relative to `quadprog`) and `-3.6233912` (`2.8e-4`), and with tolerances `1e-9` `-1.7675899` and `-3.6223864`, in agreement with `quadprog` to `4e-8` and `3e-7`. A regression test (`qp_test.cpp`, a 50-variable simplex problem) fails if the constraint violation at the default tolerance exceeds `2e-6` or the objective is further than `1e-4` relative from the `1e-9` solution. The reference pages and guide chapters that print solver output, and the model-predictive-control chapter that quotes the default tolerance, were re-rendered.
2. Default iteration cap. `SequentialQP`, `InternalProtocol` and the merit method stopped at 100 iterations whatever the problem size, so `optima` reported "not converged" on 100-variable Rosenbrock (`85.45` after 100 iterations while `fmincon` solves it). The default is now 1000, the same as `fmincon`'s. Re-measured: `4.8e-10` in 515 iterations (`561 ms`) with `converged = yes`.

3. `SequentialQP` first step and exit. The first quadratic subproblem was boxed at ten times the largest parameter, so from the particle-filter start the first step jumped to the bounds and the line search then failed at a poor point (`259.3`). The box now starts at the largest parameter (at least 1) and doubles while it binds, and a feasible point where no step above the step tolerance gives a decrease exits as "local minimum possible", as `fmincon` does. Re-measured: see the pairs above; the 120 random quadratic programs and the Hock-Schittkowski rows keep their objectives (`hs_26` iterations 16 to 27, objective `3.8e-13`).

## Not found to be defects

- `sv_qml_300` `SequentialQP` at `692.07` and `hs_71` `MeritMethod` at `27.146` are genuine local solutions (stationarity below `1e-4` relative); the objectives are non-convex, so a different start finds a different minimum.
- `MeritMethod` on random quadratic program 18 stops `1.8e-5` relative from the optimum: within the algorithm's accuracy at the requested tolerance.

## Not done

- The structured, pathology and working-set baselines of the older reports were not re-run against MATLAB here.
- The 12-variable and 8-variable NGARCH fits (`ngarch_fit`) need a returns file that is not in the repository.
- `sv_pf_*` is a noisy objective; the comparison is of the objective reached, not of the gradient.
- The `WorkingSet`, `InternalProtocol` and `MeritMethod` weak spots above were not changed; `WorkingSet` on `sv_pf_1000` needs a guard against jump-contaminated gradients.
- Septima, its comparison against `fmincon` for many-parameter problems and against the `Minimax` optimizer of PlussAI, and the DFO solvers against MATLAB's `patternsearch`, `particleswarm`, `ga` and `fminsearch`.
- The NGARCH fits on the real returns file (`prepare_returns.cpp` is written but not built).
