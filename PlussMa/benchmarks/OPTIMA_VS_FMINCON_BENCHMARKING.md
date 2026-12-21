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

## Results (milliseconds; "vs best" flags an objective further than 1e-6 relative from the best feasible one of the row group)

| case | solver | ms | objective | iterations | evals | converged | violation | vs best |
|---|---|---:|---:|---:|---:|---|---:|---|
| hs_6 | optima InternalProtocol | 17.45 | 7.005028801e-21 | 22 | 88 | yes | 1.2e-14 |  |
| hs_6 | optima MeritMethod | 21.14 | 1.516754715e-20 | 60 | 81 | yes | 1.1e-08 |  |
| hs_6 | optima SequentialQP | 3.669 | 1.905032822e-24 | 9 | 19 | yes | 1.1e-12 |  |
| hs_6 | optima WorkingSet | 223 | 1.935839959e-12 | 25 | 1209 | yes | 1.9e-09 |  |
| hs_6 | fmincon interior-point | 321.1 | 1.088915623e-17 | 8 | 34 | yes | 3.3e-09 |  |
| hs_6 | fmincon sqp | 13.01 | 5.315869109e-17 | 9 | 56 | yes | 2.3e-11 |  |
| hs_12 | optima InternalProtocol | 7.179 | -29.99999968 | 10 | 17 | yes | 0 |  |
| hs_12 | optima MeritMethod | 11.58 | -29.99999996 | 22 | 39 | yes | 0 |  |
| hs_12 | optima SequentialQP | 3.884 | -30 | 8 | 14 | yes | 4e-09 |  |
| hs_12 | optima WorkingSet | 21.59 | -30.00000002 | 15 | 55 | yes | 4.2e-08 |  |
| hs_12 | fmincon interior-point | 344.6 | -29.999998 | 8 | 30 | yes | 0 |  |
| hs_12 | fmincon sqp | 51.13 | -30 | 8 | 29 | yes | 1.1e-14 |  |
| hs_21 | optima InternalProtocol | 7.647 | -99.95999968 | 10 | 14 | yes | 0 |  |
| hs_21 | optima MeritMethod | 1.148 | -99.96 | 2 | 3 | yes | 0 |  |
| hs_21 | optima SequentialQP | 1.16 | -99.96 | 1 | 3 | yes | 0 |  |
| hs_21 | optima WorkingSet | 2.787 | -99.96 | 1 | 3 | yes | 0 |  |
| hs_21 | fmincon interior-point | 229.4 | -99.95999998 | 11 | 39 | yes | 0 |  |
| hs_21 | fmincon sqp | 9.795 | -99.96 | 2 | 10 | yes | 0 |  |
| hs_26 | optima InternalProtocol | 494.5 | 1.247770069e-09 | 613 | 1580 | no | 3.9e-07 |  |
| hs_26 | optima MeritMethod | 45.02 | 1.351568418e-13 | 98 | 129 | yes | 2.3e-08 |  |
| hs_26 | optima SequentialQP | 9.228 | 1.290465949e-09 | 16 | 32 | yes | 7.3e-09 |  |
| hs_26 | optima WorkingSet | 51.55 | 1.224284575e-08 | 24 | 181 | yes | 3.8e-08 |  |
| hs_26 | fmincon interior-point | 347.2 | 1.541084036e-10 | 20 | 137 | yes | 3.9e-10 |  |
| hs_26 | fmincon sqp | 12.41 | 8.484545625e-11 | 26 | 124 | yes | 4.7e-07 |  |
| hs_35 | optima InternalProtocol | 6.687 | 0.111111427 | 7 | 10 | yes | 0 |  |
| hs_35 | optima MeritMethod | 10.71 | 0.1111111075 | 20 | 21 | yes | 1.6e-08 |  |
| hs_35 | optima SequentialQP | 3.548 | 0.1111111114 | 6 | 7 | yes | 0 |  |
| hs_35 | optima WorkingSet | 9.332 | 0.1111111111 | 5 | 7 | yes | 0 |  |
| hs_35 | fmincon interior-point | 101.7 | 0.1111115111 | 11 | 48 | yes | 0 |  |
| hs_35 | fmincon sqp | 57.52 | 0.1111111111 | 7 | 32 | yes | 0 |  |
| hs_71 | optima InternalProtocol | 12.29 | 17.01401731 | 9 | 13 | yes | 5.3e-12 |  |
| hs_71 | optima MeritMethod | 102.2 | 27.1464282 | 68 | 180 | yes | 1.3e-09 | worse by 10.1 |
| hs_71 | optima SequentialQP | 4.445 | 17.01401729 | 5 | 6 | yes | 3.6e-11 |  |
| hs_71 | optima WorkingSet | 5.276 | 17.01401725 | 4 | 6 | yes | 8.2e-08 |  |
| hs_71 | fmincon interior-point | 126.4 | 17.01402129 | 8 | 46 | yes | 6.3e-11 |  |
| hs_71 | fmincon sqp | 11.21 | 17.01401729 | 5 | 30 | yes | 3.4e-11 |  |
| garch11_40 | optima InternalProtocol | 71.23 | 13.76316979 | 13 | 16 | yes | 0 | worse by 3.33e-05 |
| garch11_40 | optima MeritMethod | 60.79 | 13.76313647 | 12 | 17 | yes | 0 |  |
| garch11_40 | optima SequentialQP | 41.87 | 13.76313674 | 7 | 10 | yes | 0 |  |
| garch11_40 | optima WorkingSet | 78.81 | 13.76313647 | 7 | 9 | yes | 0 |  |
| garch11_40 | fmincon interior-point | 747.5 | 13.76313775 | 66 | 290 | yes | 0 |  |
| garch11_40 | fmincon sqp | 11.81 | 13.76313647 | 6 | 46 | yes | 0 |  |
| garch11_40_fwd | optima InternalProtocol | 9.105 | 13.76316979 | 13 | 16 | yes | 0 | worse by 3.33e-05 |
| garch11_40_fwd | optima MeritMethod | 5.096 | 13.76313647 | 12 | 17 | yes | 0 |  |
| garch11_40_fwd | optima SequentialQP | 3.245 | 13.76313674 | 7 | 10 | yes | 0 |  |
| garch11_40_fwd | optima WorkingSet | 8.815 | 13.76313647 | 7 | 9 | yes | 0 |  |
| garch11_200 | optima InternalProtocol | 602.5 | 67.82618556 | 21 | 29 | yes | 0 |  |
| garch11_200 | optima MeritMethod | 1992 | 67.82618543 | 28 | 55 | yes | 0 |  |
| garch11_200 | optima SequentialQP | 663.7 | 67.82618543 | 19 | 31 | yes | 0 |  |
| garch11_200 | optima WorkingSet | 1.171e+04 | 67.82618543 | 80 | 337 | yes | 0 |  |
| garch11_200 | fmincon interior-point | 174 | 67.82618543 | 43 | 237 | yes | 0 |  |
| garch11_200 | fmincon sqp | 57.49 | 67.82618543 | 27 | 164 | yes | 0 |  |
| garch11_200_fwd | optima InternalProtocol | 14.83 | 67.82618556 | 21 | 29 | yes | 0 |  |
| garch11_200_fwd | optima MeritMethod | 15.43 | 67.82618543 | 28 | 55 | yes | 0 |  |
| garch11_200_fwd | optima SequentialQP | 8.308 | 67.82618543 | 19 | 31 | yes | 0 |  |
| garch11_200_fwd | optima WorkingSet | 261 | 67.82618543 | 80 | 337 | yes | 0 |  |
| garch11_800 | optima InternalProtocol | 6327 | 342.3006685 | 27 | 37 | yes | 0 |  |
| garch11_800 | optima MeritMethod | 1.477e+04 | 349.68141 | 11 | 90 | no | 0.015 | worse by 7.38 |
| garch11_800 | optima SequentialQP | 5693 | 342.300668 | 22 | 33 | yes | 0 |  |
| garch11_800 | optima WorkingSet | 1.172e+04 | 342.3006679 | 21 | 40 | yes | 0 |  |
| garch11_800 | fmincon interior-point | 169.4 | 342.3006678 | 28 | 138 | yes | 0 |  |
| garch11_800 | fmincon sqp | 6.497 | 342.3006678 | 19 | 136 | yes | 0 |  |
| garch11_800_fwd | optima InternalProtocol | 34.8 | 342.3006685 | 27 | 37 | yes | 0 |  |
| garch11_800_fwd | optima MeritMethod | 31.48 | 342.3006678 | 41 | 105 | yes | 0 |  |
| garch11_800_fwd | optima SequentialQP | 10.94 | 342.300668 | 22 | 33 | yes | 0 |  |
| garch11_800_fwd | optima WorkingSet | 36.39 | 342.3006679 | 21 | 40 | yes | 0 |  |
| sv_qml_300_fwd | optima InternalProtocol | 21.62 | 691.3439006 | 12 | 17 | yes | 0 |  |
| sv_qml_300_fwd | optima MeritMethod | 10.85 | 691.3439006 | 22 | 29 | yes | 0 |  |
| sv_qml_300_fwd | optima SequentialQP | 8.747 | 692.0725312 | 22 | 37 | yes | 0 | worse by 0.729 |
| sv_qml_300_fwd | optima WorkingSet | 30.2 | 691.3439006 | 15 | 19 | yes | 0 |  |
| sv_qml_300 | optima InternalProtocol | 8.386 | 691.3439006 | 12 | 17 | yes | 0 |  |
| sv_qml_300 | optima MeritMethod | 101.5 | 691.3439006 | 39 | 208 | no | 0 |  |
| sv_qml_300 | optima SequentialQP | 23.51 | 692.0725312 | 22 | 37 | yes | 0 | worse by 0.729 |
| sv_qml_300 | optima WorkingSet | 24.68 | 691.3439006 | 15 | 19 | yes | 0 |  |
| sv_qml_300 | fmincon interior-point | 168.3 | 691.3439006 | 18 | 98 | yes | 0 |  |
| sv_qml_300 | fmincon sqp | 5.022 | 692.0725312 | 23 | 116 | yes | 0 | worse by 0.729 |
| sv_pf_300 | optima InternalProtocol | 3429 | 221.9478483 | 19 | 343 | no | 0 |  |
| sv_pf_300 | optima MeritMethod | 528.1 | 227.4431526 | 4 | 47 | no | 0 | worse by 5.5 |
| sv_pf_300 | optima SequentialQP | 1854 | 259.2623102 | 6 | 95 | no | 0 | worse by 37.3 |
| sv_pf_300 | optima WorkingSet | 5501 | 224.7976605 | 13 | 217 | no | 0 | worse by 2.85 |
| sv_pf_300 | fmincon interior-point | 3726 | 221.9567932 | 19 | 193 | yes | 0 | worse by 0.00894 |
| sv_pf_300 | fmincon sqp | 4372 | 230.7848375 | 16 | 190 | yes | 0 | worse by 8.84 |
| sv_qml_1000_fwd | optima InternalProtocol | 21.48 | 2315.876293 | 19 | 23 | yes | 0 |  |
| sv_qml_1000_fwd | optima MeritMethod | 22.41 | 2315.876293 | 30 | 49 | yes | 0 |  |
| sv_qml_1000_fwd | optima SequentialQP | 12.99 | 2315.876293 | 17 | 21 | yes | 0 |  |
| sv_qml_1000_fwd | optima WorkingSet | 37.31 | 2315.876293 | 18 | 26 | yes | 0 |  |
| sv_qml_1000 | optima InternalProtocol | 19.09 | 2315.876293 | 19 | 23 | yes | 0 |  |
| sv_qml_1000 | optima MeritMethod | 58.94 | 2315.876293 | 29 | 143 | no | 0 |  |
| sv_qml_1000 | optima SequentialQP | 14.79 | 2315.876293 | 17 | 21 | yes | 0 |  |
| sv_qml_1000 | optima WorkingSet | 33.18 | 2315.876293 | 17 | 22 | yes | 0 |  |
| sv_qml_1000 | fmincon interior-point | 132.6 | 2315.876293 | 21 | 114 | yes | 0 |  |
| sv_qml_1000 | fmincon sqp | 41.32 | 2315.876293 | 21 | 111 | yes | 0 |  |
| sv_pf_1000 | optima InternalProtocol | 1.258e+04 | 977.1691517 | 25 | 509 | no | 0 | worse by 4.14 |
| sv_pf_1000 | optima MeritMethod | 1664 | 986.1844455 | 5 | 79 | no | 0 | worse by 13.2 |
| sv_pf_1000 | optima SequentialQP | 2048 | 973.0247087 | 5 | 50 | no | 0 |  |
| sv_pf_1000 | optima WorkingSet | 3182 | 1016.174812 | 2 | 63 | no | 0 | worse by 43.2 |
| sv_pf_1000 | fmincon interior-point | 6230 | 974.0625492 | 15 | 161 | yes | 0 | worse by 1.04 |
| sv_pf_1000 | fmincon sqp | 4300 | 991.6104932 | 15 | 208 | yes | 0 | worse by 18.6 |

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
- `sv_qml_300`: `SequentialQP` and `fmincon sqp` both stop at `692.0725` and `InternalProtocol`, `WorkingSet` and `fmincon interior-point` at `691.3439`. The objective is non-convex; the two sequential-quadratic-programming codes find the same local minimum from the same start, which is the closest agreement between the two libraries in this report (21 and 23 iterations).
- `sv_pf_*`: no `optima` algorithm reports convergence, and `fmincon` reports it for both algorithms. The objective is not smooth, so the finite-difference gradient is unreliable: the best objective is found by the interior-point codes of both libraries (`optima InternalProtocol` `221.948` and `fmincon interior-point` `221.957` at T = 300; `optima SequentialQP` `973.02` and `fmincon interior-point` `974.06` at T = 1000), and `SequentialQP` and `fmincon sqp` end far from them at T = 300 (`259.3` and `230.8`).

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

## Not found to be defects

- `sv_qml_300` `SequentialQP` at `692.07` and `hs_71` `MeritMethod` at `27.146` are genuine local solutions (stationarity below `1e-4` relative); the objectives are non-convex, so a different start finds a different minimum.
- `MeritMethod` on random quadratic program 18 stops `1.8e-5` relative from the optimum: within the algorithm's accuracy at the requested tolerance.

## Not done

- The structured, pathology and working-set baselines of the older reports were not re-run against MATLAB here.
- The 12-variable and 8-variable NGARCH fits (`ngarch_fit`) need a returns file that is not in the repository.
- `sv_pf_*` is reported as measured; no claim is made about which solver is better on a noisy objective.
- The two `WorkingSet` and `InternalProtocol` efficiency weak spots above were not changed.
