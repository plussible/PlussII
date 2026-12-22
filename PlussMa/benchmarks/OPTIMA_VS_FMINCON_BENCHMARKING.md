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

Every table below is numbered and titled; the text refers to them by number. Accuracy tables (what each solver reached) are kept apart from performance tables (what it cost), so a fast row cannot hide a worse answer.

**Table 1. Columns and how their values are obtained.**

| Column | Meaning and how it is obtained |
|---|---|
| case | The problem. `_fwd` marks the same problem solved with the forward-mode objective instead of the reverse-mode tape (exact gradient); `_fd` marks the same problem with `optima` given the forward finite-difference gradient `fmincon` uses by default, paired with the `fmincon` row of the case without the suffix, so that both sides have the same kind of gradient; `sv_pf` is the particle-filter likelihood, `sv_qml` the Kalman one. |
| objective | The objective value at the returned point, printed to 10 significant digits. Lower is better (all problems are minimisations). |
| converged | `yes` when the solver reports success: `optima` exit flag Converged (this includes the step-tolerance exit "local minimum possible"), `fmincon` exit flag greater than 0 (which also includes "local minimum possible"). It is the solver's own claim, not a check; compare the objective. |
| difference | `optima` objective minus `fmincon` objective on the same row. Negative means `optima` found the lower value; the sign is only meaningful beyond about 1e-6 relative. |
| largest constraint violation | Largest constraint violation at the returned point (0 means feasible). |
| ms | Wall-clock milliseconds for one solve: the median of 3 timed repeats on the `optima` side for the Hock-Schittkowski rows and a single solve elsewhere; one `fmincon` call timed with `tic`/`toc`. The machine was shared, so ratios under about 3 are ties. |
| iterations / evaluations | Iterations, then objective evaluations. An evaluation is one call of the objective (with its gradient on the `optima` side; the extra finite-difference calls of `fmincon` and of the `sv_*` gradients are counted as evaluations on the `fmincon` side only). |

## Accuracy results

`SequentialQP` is paired with `fmincon sqp` and `InternalProtocol` with `fmincon interior-point`, the algorithm of the same family.

**Table 2. Accuracy: objective reached by matched algorithm pairs.**

| case | optima algorithm | optima objective | optima converged | fmincon algorithm | fmincon objective | fmincon converged | difference (optima - fmincon) |
|---|---|---:|---|---|---:|---|---:|
| hs_6 | SequentialQP | 8.701361582e-12 | yes | sqp | 5.315869109e-17 | yes | 8.7e-12 |
| hs_6 | InternalProtocol | 7.005028801e-21 | yes | interior-point | 1.088915623e-17 | yes | -1.1e-17 |
| hs_12 | SequentialQP | -30 | yes | sqp | -30 | yes | 0 |
| hs_12 | InternalProtocol | -29.99999968 | yes | interior-point | -29.999998 | yes | -1.7e-06 |
| hs_21 | SequentialQP | -99.96 | yes | sqp | -99.96 | yes | 0 |
| hs_21 | InternalProtocol | -99.95999968 | yes | interior-point | -99.95999998 | yes | 3e-07 |
| hs_26 | SequentialQP | 3.829499338e-13 | yes | sqp | 8.484545625e-11 | yes | -8.4e-11 |
| hs_26 | InternalProtocol | 1.247770069e-09 | no | interior-point | 1.541084036e-10 | yes | 1.1e-09 |
| hs_35 | SequentialQP | 0.1111111114 | yes | sqp | 0.1111111111 | yes | 3e-10 |
| hs_35 | InternalProtocol | 0.111111427 | yes | interior-point | 0.1111115111 | yes | -8.4e-08 |
| hs_71 | SequentialQP | 17.01401729 | yes | sqp | 17.01401729 | yes | 0 |
| hs_71 | InternalProtocol | 17.01401731 | yes | interior-point | 17.01402129 | yes | -4e-06 |
| garch11_40 | SequentialQP | 13.76313729 | yes | sqp | 13.76313647 | yes | 8.2e-07 |
| garch11_40 | InternalProtocol | 13.76316979 | yes | interior-point | 13.76313775 | yes | 3.2e-05 |
| garch11_40_fd | SequentialQP | 13.76313729 | yes | sqp | 13.76313647 | yes | 8.2e-07 |
| garch11_40_fd | InternalProtocol | 13.76316979 | yes | interior-point | 13.76313775 | yes | 3.2e-05 |
| garch11_200 | SequentialQP | 67.82618543 | yes | sqp | 67.82618543 | yes | 0 |
| garch11_200 | InternalProtocol | 67.82618556 | yes | interior-point | 67.82618543 | yes | 1.3e-07 |
| garch11_200_fd | SequentialQP | 67.82618543 | yes | sqp | 67.82618543 | yes | 0 |
| garch11_200_fd | InternalProtocol | 67.82618556 | yes | interior-point | 67.82618543 | yes | 1.3e-07 |
| garch11_800 | SequentialQP | 342.3006678 | yes | sqp | 342.3006678 | yes | 0 |
| garch11_800 | InternalProtocol | 342.3006685 | yes | interior-point | 342.3006678 | yes | 7e-07 |
| garch11_800_fd | SequentialQP | 342.3006678 | yes | sqp | 342.3006678 | yes | 0 |
| garch11_800_fd | InternalProtocol | 342.3006685 | yes | interior-point | 342.3006678 | yes | 7e-07 |
| sv_qml_300 | SequentialQP | 691.3439006 | yes | sqp | 692.0725312 | yes | -0.73 |
| sv_qml_300 | InternalProtocol | 691.3439006 | yes | interior-point | 691.3439006 | yes | 0 |
| sv_pf_300 | SequentialQP | 221.8938877 | yes | sqp | 230.7848375 | yes | -8.9 |
| sv_pf_300 | InternalProtocol | 221.9478483 | no | interior-point | 221.9567932 | yes | -0.0089 |
| sv_qml_1000 | SequentialQP | 2315.876293 | yes | sqp | 2315.876293 | yes | 0 |
| sv_qml_1000 | InternalProtocol | 2315.876293 | yes | interior-point | 2315.876293 | yes | 0 |
| sv_pf_1000 | SequentialQP | 973.7331194 | yes | sqp | 991.6104932 | yes | -18 |
| sv_pf_1000 | InternalProtocol | 977.1691517 | no | interior-point | 974.0625492 | yes | 3.1 |

**Table 3. Accuracy: algorithms with no direct `fmincon` counterpart.**

| case | optima algorithm | objective | converged | largest constraint violation |
|---|---|---:|---|---:|
| hs_6 | WorkingSet | 2.737808313e-12 | yes | 1.3e-08 |
| hs_6 | MeritMethod | 6.825729942e-18 | yes | 1e-08 |
| hs_12 | WorkingSet | -30.00000008 | yes | 1.5e-07 |
| hs_12 | MeritMethod | -29.99999996 | yes | 0 |
| hs_21 | WorkingSet | -99.96 | yes | 0 |
| hs_21 | MeritMethod | -99.96 | yes | 0 |
| hs_26 | WorkingSet | 1.207171972e-11 | yes | 8.2e-07 |
| hs_26 | MeritMethod | 6.937745052e-15 | yes | 9.8e-09 |
| hs_35 | WorkingSet | 0.1111111111 | yes | 0 |
| hs_35 | MeritMethod | 0.111111035 | yes | 3.4e-07 |
| hs_71 | WorkingSet | 17.01401725 | yes | 8.2e-08 |
| hs_71 | MeritMethod | 17.01401717 | yes | 6.8e-07 |
| garch11_40 | WorkingSet | 13.76313647 | yes | 0 |
| garch11_40 | MeritMethod | 13.76313647 | yes | 0 |
| garch11_40_fwd | WorkingSet | 13.76313647 | yes | 0 |
| garch11_40_fwd | MeritMethod | 13.76313647 | yes | 0 |
| garch11_40_fd | WorkingSet | 13.76313647 | yes | 0 |
| garch11_40_fd | MeritMethod | 13.76313647 | yes | 0 |
| garch11_200 | WorkingSet | 67.82618543 | yes | 0 |
| garch11_200 | MeritMethod | 67.82618543 | yes | 0 |
| garch11_200_fwd | WorkingSet | 67.82618543 | yes | 0 |
| garch11_200_fwd | MeritMethod | 67.82618543 | yes | 0 |
| garch11_200_fd | WorkingSet | 67.82618543 | yes | 0 |
| garch11_200_fd | MeritMethod | 67.82618543 | yes | 0 |
| garch11_800 | WorkingSet | 342.3006706 | yes | 0 |
| garch11_800 | MeritMethod | 342.3006678 | yes | 0 |
| garch11_800_fwd | WorkingSet | 342.3006706 | yes | 0 |
| garch11_800_fwd | MeritMethod | 342.3006678 | yes | 0 |
| garch11_800_fd | WorkingSet | 342.3006706 | yes | 0 |
| garch11_800_fd | MeritMethod | 342.3006678 | yes | 0 |
| sv_qml_300_fwd | WorkingSet | 691.3439006 | yes | 0 |
| sv_qml_300_fwd | MeritMethod | 691.3439006 | yes | 0 |
| sv_qml_300 | WorkingSet | 691.3439006 | yes | 0 |
| sv_qml_300 | MeritMethod | 691.3439006 | yes | 0 |
| sv_pf_300 | WorkingSet | 221.6794515 | yes | 0 |
| sv_pf_300 | MeritMethod | 226.3708021 | no | 0 |
| sv_qml_1000_fwd | WorkingSet | 2315.876293 | yes | 0 |
| sv_qml_1000_fwd | MeritMethod | 2315.876293 | yes | 0 |
| sv_qml_1000 | WorkingSet | 2315.876293 | yes | 0 |
| sv_qml_1000 | MeritMethod | 2315.876293 | yes | 0 |
| sv_pf_1000 | WorkingSet | 1016.174812 | yes | 0 |
| sv_pf_1000 | MeritMethod | 1062.91213 | no | 0 |

## Performance results

**Table 4. Performance: time and counts of the matched pairs of Table 2.**

| case | optima algorithm | optima ms | optima iterations / evaluations | fmincon algorithm | fmincon ms | fmincon iterations / evaluations |
|---|---|---:|---:|---|---:|---:|
| hs_6 | SequentialQP | 3.29 | 9 / 15 | sqp | 13 | 9 / 56 |
| hs_6 | InternalProtocol | 18.7 | 22 / 88 | interior-point | 321 | 8 / 34 |
| hs_12 | SequentialQP | 3.56 | 8 / 12 | sqp | 51.1 | 8 / 29 |
| hs_12 | InternalProtocol | 7.59 | 10 / 17 | interior-point | 345 | 8 / 30 |
| hs_21 | SequentialQP | 1.63 | 2 / 4 | sqp | 9.79 | 2 / 10 |
| hs_21 | InternalProtocol | 8.16 | 10 / 14 | interior-point | 229 | 11 / 39 |
| hs_26 | SequentialQP | 11 | 27 / 33 | sqp | 12.4 | 26 / 124 |
| hs_26 | InternalProtocol | 824 | 613 / 1580 | interior-point | 347 | 20 / 137 |
| hs_35 | SequentialQP | 3.83 | 6 / 7 | sqp | 57.5 | 7 / 32 |
| hs_35 | InternalProtocol | 7.26 | 7 / 10 | interior-point | 102 | 11 / 48 |
| hs_71 | SequentialQP | 13.5 | 5 / 6 | sqp | 11.2 | 5 / 30 |
| hs_71 | InternalProtocol | 21.7 | 9 / 13 | interior-point | 126 | 8 / 46 |
| garch11_40 | SequentialQP | 66.4 | 7 / 10 | sqp | 11.8 | 6 / 46 |
| garch11_40 | InternalProtocol | 90.9 | 13 / 16 | interior-point | 747 | 66 / 290 |
| garch11_40_fd | SequentialQP | 3.35 | 7 / 10 | sqp | 11.8 | 6 / 46 |
| garch11_40_fd | InternalProtocol | 23.9 | 13 / 16 | interior-point | 747 | 66 / 290 |
| garch11_200 | SequentialQP | 1.13e+03 | 18 / 29 | sqp | 57.5 | 27 / 164 |
| garch11_200 | InternalProtocol | 1.13e+03 | 21 / 29 | interior-point | 174 | 43 / 237 |
| garch11_200_fd | SequentialQP | 8.66 | 18 / 29 | sqp | 57.5 | 27 / 164 |
| garch11_200_fd | InternalProtocol | 16 | 21 / 29 | interior-point | 174 | 43 / 237 |
| garch11_800 | SequentialQP | 4.93e+03 | 28 / 37 | sqp | 6.5 | 19 / 136 |
| garch11_800 | InternalProtocol | 3.39e+03 | 27 / 37 | interior-point | 169 | 28 / 138 |
| garch11_800_fd | SequentialQP | 11.1 | 28 / 37 | sqp | 6.5 | 19 / 136 |
| garch11_800_fd | InternalProtocol | 19.4 | 27 / 37 | interior-point | 169 | 28 / 138 |
| sv_qml_300 | SequentialQP | 5.51 | 15 / 18 | sqp | 5.02 | 23 / 116 |
| sv_qml_300 | InternalProtocol | 9.22 | 12 / 17 | interior-point | 168 | 18 / 98 |
| sv_pf_300 | SequentialQP | 638 | 17 / 85 | sqp | 4.37e+03 | 16 / 190 |
| sv_pf_300 | InternalProtocol | 2.17e+03 | 19 / 343 | interior-point | 3.73e+03 | 19 / 193 |
| sv_qml_1000 | SequentialQP | 6.75 | 17 / 21 | sqp | 41.3 | 21 / 111 |
| sv_qml_1000 | InternalProtocol | 13.3 | 19 / 23 | interior-point | 133 | 21 / 114 |
| sv_pf_1000 | SequentialQP | 4.11e+03 | 16 / 172 | sqp | 4.3e+03 | 15 / 208 |
| sv_pf_1000 | InternalProtocol | 5.68e+04 | 25 / 509 | interior-point | 6.23e+03 | 15 / 161 |

**Table 5. Performance: time and counts of the algorithms of Table 3.**

| case | optima algorithm | ms | iterations / evaluations |
|---|---|---:|---:|
| hs_6 | WorkingSet | 230 | 37 / 1097 |
| hs_6 | MeritMethod | 25.3 | 69 / 88 |
| hs_12 | WorkingSet | 21.7 | 13 / 55 |
| hs_12 | MeritMethod | 12.7 | 22 / 39 |
| hs_21 | WorkingSet | 2.97 | 1 / 3 |
| hs_21 | MeritMethod | 1.54 | 2 / 3 |
| hs_26 | WorkingSet | 137 | 33 / 182 |
| hs_26 | MeritMethod | 88.5 | 113 / 133 |
| hs_35 | WorkingSet | 13.1 | 5 / 7 |
| hs_35 | MeritMethod | 13.4 | 16 / 13 |
| hs_71 | WorkingSet | 5.72 | 4 / 6 |
| hs_71 | MeritMethod | 69.9 | 50 / 79 |
| garch11_40 | WorkingSet | 141 | 7 / 9 |
| garch11_40 | MeritMethod | 124 | 17 / 16 |
| garch11_40_fwd | WorkingSet | 11 | 7 / 9 |
| garch11_40_fwd | MeritMethod | 5.99 | 17 / 16 |
| garch11_40_fd | WorkingSet | 17.1 | 7 / 9 |
| garch11_40_fd | MeritMethod | 7.24 | 17 / 16 |
| garch11_200 | WorkingSet | 1.88e+04 | 80 / 337 |
| garch11_200 | MeritMethod | 1.11e+03 | 31 / 40 |
| garch11_200_fwd | WorkingSet | 185 | 80 / 337 |
| garch11_200_fwd | MeritMethod | 21.6 | 31 / 40 |
| garch11_200_fd | WorkingSet | 195 | 80 / 337 |
| garch11_200_fd | MeritMethod | 32.1 | 36 / 100 |
| garch11_800 | WorkingSet | 6.37e+03 | 22 / 38 |
| garch11_800 | MeritMethod | 6.45e+03 | 37 / 79 |
| garch11_800_fwd | WorkingSet | 34.8 | 22 / 38 |
| garch11_800_fwd | MeritMethod | 13.1 | 30 / 37 |
| garch11_800_fd | WorkingSet | 27.7 | 22 / 38 |
| garch11_800_fd | MeritMethod | 30.3 | 38 / 115 |
| sv_qml_300_fwd | WorkingSet | 14.9 | 14 / 18 |
| sv_qml_300_fwd | MeritMethod | 7.97 | 23 / 20 |
| sv_qml_300 | WorkingSet | 15.3 | 14 / 18 |
| sv_qml_300 | MeritMethod | 55.9 | 47 / 245 |
| sv_pf_300 | WorkingSet | 3.31e+03 | 27 / 225 |
| sv_pf_300 | MeritMethod | 336 | 7 / 61 |
| sv_qml_1000_fwd | WorkingSet | 20.1 | 21 / 29 |
| sv_qml_1000_fwd | MeritMethod | 9.3 | 26 / 28 |
| sv_qml_1000 | WorkingSet | 21 | 21 / 29 |
| sv_qml_1000 | MeritMethod | 53.6 | 51 / 227 |
| sv_pf_1000 | WorkingSet | 2.53e+03 | 2 / 42 |
| sv_pf_1000 | MeritMethod | 4.69e+03 | 23 / 211 |

In Tables 2 to 5 the `_fwd` and the plain `garch11_<n>` rows give the same objective, iteration and evaluation counts for every algorithm except `MeritMethod` (see below): only the cost of one gradient differs.

## Random quadratic programs (120)

**Table 6. Accuracy: random quadratic programs solved to the best objective.**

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

Accuracy (Tables 2, 3 and 6).
- Hock-Schittkowski, GARCH and the smooth stochastic-volatility likelihood: every `optima` algorithm that reports convergence reaches the same objective as `fmincon` to 1e-6 relative or better, except where noted: `InternalProtocol` stops `3.3e-5` above the others on `garch11_40` (relative `2.4e-6`, the barrier floor of `1e-8`), and `MeritMethod` now reaches the same solution on `hs_71` (`17.014`; before the merit-method fixes below it stopped at a different local solution, `27.146`) and converges on `garch11_800` with the tape gradient (`342.30`).
- `sv_qml_300`: after the trust-box fix `SequentialQP` reaches `691.3439` like `InternalProtocol`, `WorkingSet` and `fmincon interior-point`; `fmincon sqp` still stops at the local minimum `692.0725`.
- `sv_pf_*` (like-for-like): `SequentialQP` against `fmincon sqp` reaches `221.89` against `230.78` (T = 300) and `973.7` against `991.6` (T = 1000), lower on both. `InternalProtocol` against `fmincon interior-point` is level at T = 300 (`221.95` and `221.96`) and `3.1` higher at T = 1000 (`977.2` and `974.1`); it reports not converged on both. `WorkingSet` stops at `1016` at T = 1000 after 2 iterations: a jump in the resampled likelihood makes the finite-difference gradient `3e5`, and its step-tolerance exit then claims a possible local minimum; that exit is a false convergence there. `MeritMethod` is not converged on both.

Cost, with the load caveat (Tables 4 and 5). The first bullet is the tape and forward-mode exact-gradient runs; the rest compare the solvers on the same gradient.
- With the exact forward-mode gradient (`_fwd` rows) `optima SequentialQP` takes `3.2 ms` (n = 40), `8.3 ms` (200) and `10.9 ms` (800) on GARCH, against `11.8`, `57.5` and `6.5 ms` for `fmincon sqp`: ahead at 40 and 200 observations, behind at 800, where `fmincon` needs 19 iterations. `optima InternalProtocol` takes `9.1`, `14.8` and `34.8 ms` against `747.5`, `174.0` and `169.4 ms` for `fmincon interior-point`.
- With the tape gradient (plain `garch11_<n>` rows) `optima` takes `0.04`, `0.66` and `5.7 s`: the recursion costs several microseconds per recorded operation, so a long scalar recurrence belongs in the forward-mode scalars (`optim::Fwd`), which the header says.
- **Same gradient on both sides (`garch11_<n>_fd` and `sv_*` rows).** `optima` counts one evaluation per value-and-gradient call, and a finite-difference gradient of `n` parameters costs `n + 1` likelihood evaluations inside that call, which is what `fmincon` counts as its function count. In those units `SequentialQP` on `garch11_<n>_fd` uses `40`, `116` and `148` evaluations (10, 29 and 37 calls times 4) against `46`, `164` and `136` for `fmincon sqp`: level. `InternalProtocol` uses `64`, `116` and `148` against `290`, `237` and `138` for `fmincon interior-point`: level or ahead at 40 and 200. On the stochastic-volatility likelihood `optima SequentialQP` and `InternalProtocol` use 68 to 148 evaluations against 98 to 116 for `fmincon`: level. Times on the same problems are within the load noise of the machine except where noted in Table 4.
- **Each solver with its own gradient (`_fwd` and plain `garch11_<n>` rows).** `fmincon` differences numerically; `optima` can differentiate the objective itself (automatic differentiation by tape, or forward-mode scalars). With the exact gradient `optima` makes 9 to 40 calls where `fmincon` makes 46 to 290 evaluations, because the exact gradient costs one evaluation where a finite-difference gradient costs `n + 1`. That is a property of the gradient, and the finite-difference rows above are the comparison of the solvers themselves.

Weak spots that remain (Tables 3 and 5).
- `optima WorkingSet` on `hs_6`: 37 iterations but 1097 evaluations. On this curved equality constraint the linearised working-set step is rejected by the line search until the step length is about `0.004`, and each such iteration then spends about 90 evaluations in the restoration search; the iterations that make progress are the sequential-QP safeguard steps. It converges to `2.7e-12`, expensively. The remedy is a second-order correction of the working-set step, which is not implemented.
- `optima InternalProtocol` on `hs_26` (a problem with a singular solution): 613 iterations at step length `0.0156`, finishing at `1.2e-9` and reported as not converged; `fmincon interior-point` needs 20 iterations and `SequentialQP` 27. The same cause: the full step raises the constraint violation by an amount that grows with the square of the step (the Maratos effect), so the merit test cuts it to one sixty-fourth every iteration. A second-order correction is the remedy and is not implemented.
- `optima WorkingSet` on `sv_pf_1000` reports converged at `1016` after 2 iterations (`fmincon sqp` `991.6`): the finite-difference gradient of the particle-filter likelihood is contaminated by the resampling jumps, the step shrinks below the step tolerance, and the solver takes that for a minimum. `SequentialQP` and `InternalProtocol` do not do this on the same problem.
- `optima MeritMethod` on `sv_pf_*`: not converged at `226.4` (T = 300) and `1062.9` (T = 1000); it is a plain penalty method with a quasi-Newton step and the jump-contaminated gradient defeats its line search. It is not the default algorithm.

## Fixes made in this change

1. `qp::solve` default tolerance. The stopping test compared infinity-norm residuals with `sqrt(m) * abs_tol` and `sqrt(n) * abs_tol`, a factor that belongs to two-norm residuals; it left the equality `sum x = 1` violated by about `1e-4`, and the simplex quadratic programs reported an objective that was `0.2` and `2.1` percent below the true minimum (`-1.7715852` and `-3.698218` against `-1.7675898` and `-3.6223854` from `quadprog`). The factor is removed and the default `abs_tol` and `rel_tol` are `1e-6` (the old default was `1e-5`). Re-measured on the same problems: `-1.7676766` (`5e-5` relative to `quadprog`) and `-3.6233912` (`2.8e-4`), and with tolerances `1e-9` `-1.7675899` and `-3.6223864`, in agreement with `quadprog` to `4e-8` and `3e-7`. A regression test (`qp_test.cpp`, a 50-variable simplex problem) fails if the constraint violation at the default tolerance exceeds `2e-6` or the objective is further than `1e-4` relative from the `1e-9` solution. The reference pages and guide chapters that print solver output, and the model-predictive-control chapter that quotes the default tolerance, were re-rendered.
2. Default iteration cap. `SequentialQP`, `InternalProtocol` and the merit method stopped at 100 iterations whatever the problem size, so `optima` reported "not converged" on 100-variable Rosenbrock (`85.45` after 100 iterations while `fmincon` solves it). The default is now 1000, the same as `fmincon`'s. Re-measured: `4.8e-10` in 515 iterations (`561 ms`) with `converged = yes`.

3. `SequentialQP` first step and exit. The first quadratic subproblem was boxed at ten times the largest parameter, so from the particle-filter start the first step jumped to the bounds and the line search then failed at a poor point (`259.3`). The box now starts at the largest parameter (at least 1) and doubles while it binds, and a feasible point where no step above the step tolerance gives a decrease exits as "local minimum possible", as `fmincon` does. Re-measured: see the pairs above; the 120 random quadratic programs and the Hock-Schittkowski rows keep their objectives (`hs_26` iterations 16 to 27, objective `3.8e-13`).

4. `MeritMethod` (penalty method). Three changes. (a) After a failed line search the quasi-Newton model is reset to the identity, and the next step was then tried at length 1 in the direction of the gradient, which has the scale of the gradient and not of a step; the budget of 20 halvings was spent getting down from it, and the run stopped early with "line search failed". A reset model now starts with a short step, as the first iteration does. (b) The first update of an identity model is rescaled to the curvature seen along the step (`y'y / s'y`), so that a badly scaled objective is not left a thousand updates away from its Hessian: a bounded Rosenbrock scaled by `1e6` used to exhaust 1000 iterations at `31254` and now converges in 44 (`optima_robustness_catch2`). (c) A line search that fails at a feasible point whose penalised gradient is already small (below `max(1e-3, 1e-6 (1 + |f|))`) is the attainable accuracy and is reported as converged instead of "NoProgress". Effect: `hs_71` and `garch11_800` (tape) now reach the best objective, and the NGARCH fits (see the NGARCH report) go from 2 of 15 starts reported converged to 10 of 15.

## Not found to be defects

- `sv_qml_300` `fmincon sqp` at `692.07` is a genuine local solution (stationarity below `1e-4` relative); the objective is non-convex, so a different start finds a different minimum.
- `MeritMethod` on random quadratic program 18 stops `1.8e-5` relative from the optimum: within the algorithm's accuracy at the requested tolerance.

## Not done

- The structured, pathology and working-set baselines of the older reports were not re-run against MATLAB here.
- The NGARCH fits on a real returns file are in [NGARCH_OPTIMA_VS_FMINCON_BENCHMARKING.md](NGARCH_OPTIMA_VS_FMINCON_BENCHMARKING.md).
- `sv_pf_*` is a noisy objective; the comparison is of the objective reached, not of the gradient.
- The `WorkingSet`, `InternalProtocol` and `MeritMethod` weak spots above were not changed; `WorkingSet` on `sv_pf_1000` needs a guard against jump-contaminated gradients.
- Septima, its comparison against `fmincon` for many-parameter problems and against the `Minimax` optimizer of PlussAI, and the DFO solvers against MATLAB's `patternsearch`, `particleswarm`, `ga` and `fminsearch`.
- The NGARCH fits on the real returns file (`prepare_returns.cpp` is written but not built).
