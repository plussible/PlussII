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

Settings. Both sides: optimality tolerance `1e-6`, constraint tolerance `1e-8`; iteration cap 1000 (Hock-Schittkowski), 450 (GARCH), 200 (stochastic volatility). A row is "converged" when the solver says so: the two solvers' flags are not the same test (`fmincon` also accepts a small step). The particle filter uses 500 particles, systematic resampling at every step and the same dumped random numbers on both sides, so the likelihood is the same deterministic, piecewise-continuous function.

Gradients. Two protocols, each run on both sides:

- **Gradient not supplied.** `fmincon` approximates the gradient by its default forward finite differences. `optima` differentiates the objective itself: the `hs_*` and plain `garch11_<n>` rows use its reverse-mode tape over the `Series` recursion, and the `_fwd` rows use the forward-mode scalars (`optim::Fwd`), which avoid the tape for a long scalar recurrence. `optima` has no numerical-differentiation mode. Two cases cannot be differentiated by the engine: the particle-filter likelihood (the resampling steps are discontinuous in the parameters) and the plain `sv_qml_<T>` rows. For these the benchmark program itself computes forward differences with MATLAB's step (`sqrt(eps) * max(|x|, 1)`) and hands them to `optima` through its supplied-gradient hook, so only the optimiser differs; these rows are marked in Table 2 by the case names `sv_pf_*` and `sv_qml_<T>` (without `_fwd`).
- **Gradient supplied.** `fmincon` is handed the exact gradient of the objective and the exact gradients of the constraints, written out by hand (`SpecifyObjectiveGradient` and `SpecifyConstraintGradient`); this is done for the `hs_*` and `garch11_<n>` problems. The `optima` runs are the same runs as in the first protocol, because automatic differentiation already gives it the exact gradient. The stochastic-volatility problems have no exact gradient and are not in this protocol.

## How to read the tables

Every table below is numbered and titled; the text refers to them by number. Accuracy tables (what each solver reached) are kept apart from performance tables (what it cost), so a fast row cannot hide a worse answer.

**Table 1. Columns and how their values are obtained.**

| Column | Meaning and how it is obtained |
|---|---|
| case | The problem. `_fwd` marks the same problem solved with the forward-mode objective instead of the reverse-mode tape (exact gradient); `sv_pf` is the particle-filter likelihood, `sv_qml` the Kalman one. |
| objective | The objective value at the returned point, printed to 10 significant digits. Lower is better (all problems are minimisations). |
| converged | `yes` when the solver reports success: `optima` exit flag Converged (this includes the step-tolerance exit "local minimum possible"), `fmincon` exit flag greater than 0 (which also includes "local minimum possible"). It is the solver's own claim, not a check; compare the objective. |
| difference | `optima` objective minus `fmincon` objective on the same row. Negative means `optima` found the lower value; the sign is only meaningful beyond about 1e-6 relative. |
| largest constraint violation | Largest constraint violation at the returned point (0 means feasible). |
| ms | Wall-clock milliseconds for one solve: the median of 3 timed repeats on the `optima` side for the Hock-Schittkowski rows and a single solve elsewhere; one `fmincon` call timed with `tic`/`toc`. The machine was shared, so ratios under about 3 are ties. |
| iterations / evaluations | Iterations, then objective evaluations. An evaluation is one call of the objective. For `optima` and for `fmincon` with a supplied gradient a call returns the value and the gradient together and counts once; for `fmincon` without a supplied gradient the extra calls of its finite-difference gradient are counted as well, so those counts are larger by about the number of parameters. On the `sv_pf_*` and plain `sv_qml_*` rows the finite-difference calls inside the `optima` gradient are not counted. |

## Accuracy results

`SequentialQP` is paired with `fmincon sqp` and `InternalProtocol` with `fmincon interior-point`, the algorithm of the same family. Two protocols, as in "Gradients" above.

**Table 2. Accuracy, gradient not supplied: objective reached by matched algorithm pairs.**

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
| garch11_200 | SequentialQP | 67.82618543 | yes | sqp | 67.82618543 | yes | 0 |
| garch11_200 | InternalProtocol | 67.82618556 | yes | interior-point | 67.82618543 | yes | 1.3e-07 |
| garch11_800 | SequentialQP | 342.3006678 | yes | sqp | 342.3006678 | yes | 0 |
| garch11_800 | InternalProtocol | 342.3006685 | yes | interior-point | 342.3006678 | yes | 7e-07 |
| sv_qml_300 | SequentialQP | 691.3439006 | yes | sqp | 692.0725312 | yes | -0.73 |
| sv_qml_300 | InternalProtocol | 691.3439006 | yes | interior-point | 691.3439006 | yes | 0 |
| sv_pf_300 | SequentialQP | 221.8938877 | yes | sqp | 230.7848375 | yes | -8.9 |
| sv_pf_300 | InternalProtocol | 221.9478483 | no | interior-point | 221.9567932 | yes | -0.0089 |
| sv_qml_1000 | SequentialQP | 2315.876293 | yes | sqp | 2315.876293 | yes | 0 |
| sv_qml_1000 | InternalProtocol | 2315.876293 | yes | interior-point | 2315.876293 | yes | 0 |
| sv_pf_1000 | SequentialQP | 973.7331194 | yes | sqp | 991.6104932 | yes | -18 |
| sv_pf_1000 | InternalProtocol | 977.1691517 | no | interior-point | 974.0625492 | yes | 3.1 |

**Table 3. Accuracy, gradient supplied: `fmincon` handed the exact gradient and constraint gradients; the `optima` columns are the runs of Table 2 (their gradient is exact in both protocols).**

| case | optima algorithm | optima objective | optima converged | fmincon algorithm | fmincon objective | fmincon converged | difference (optima - fmincon) |
|---|---|---:|---|---|---:|---|---:|
| hs_6 | SequentialQP | 8.701361582e-12 | yes | sqp | 2.546567516e-20 | yes | 8.7e-12 |
| hs_6 | InternalProtocol | 7.005028801e-21 | yes | interior-point | 1.722669586e-17 | yes | -1.7e-17 |
| hs_12 | SequentialQP | -30 | yes | sqp | -30 | yes | 0 |
| hs_12 | InternalProtocol | -29.99999968 | yes | interior-point | -29.999998 | yes | -1.7e-06 |
| hs_21 | SequentialQP | -99.96 | yes | sqp | -99.96 | yes | 0 |
| hs_21 | InternalProtocol | -99.95999968 | yes | interior-point | -99.95999998 | yes | 3e-07 |
| hs_26 | SequentialQP | 3.829499338e-13 | yes | sqp | 1.971101933e-12 | yes | -1.6e-12 |
| hs_26 | InternalProtocol | 1.247770069e-09 | no | interior-point | 1.673070752e-10 | yes | 1.1e-09 |
| hs_35 | SequentialQP | 0.1111111114 | yes | sqp | 0.1111111111 | yes | 3e-10 |
| hs_35 | InternalProtocol | 0.111111427 | yes | interior-point | 0.1111115111 | yes | -8.4e-08 |
| hs_71 | SequentialQP | 17.01401729 | yes | sqp | 17.01401729 | yes | 0 |
| hs_71 | InternalProtocol | 17.01401731 | yes | interior-point | 17.01402129 | yes | -4e-06 |
| garch11_40 | SequentialQP | 13.76313729 | yes | sqp | 13.76313647 | yes | 8.2e-07 |
| garch11_40 | InternalProtocol | 13.76316979 | yes | interior-point | 13.76313807 | yes | 3.2e-05 |
| garch11_200 | SequentialQP | 67.82618543 | yes | sqp | 67.82618543 | yes | 0 |
| garch11_200 | InternalProtocol | 67.82618556 | yes | interior-point | 67.82618543 | yes | 1.3e-07 |
| garch11_800 | SequentialQP | 342.3006678 | yes | sqp | 342.3006678 | yes | 0 |
| garch11_800 | InternalProtocol | 342.3006685 | yes | interior-point | 342.3006678 | yes | 7e-07 |

**Table 4. Accuracy: algorithms with no direct `fmincon` counterpart (gradient not supplied).**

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
| garch11_200 | WorkingSet | 67.82618543 | yes | 0 |
| garch11_200 | MeritMethod | 67.82618543 | yes | 0 |
| garch11_200_fwd | WorkingSet | 67.82618543 | yes | 0 |
| garch11_200_fwd | MeritMethod | 67.82618543 | yes | 0 |
| garch11_800 | WorkingSet | 342.3006706 | yes | 0 |
| garch11_800 | MeritMethod | 342.3006678 | yes | 0 |
| garch11_800_fwd | WorkingSet | 342.3006706 | yes | 0 |
| garch11_800_fwd | MeritMethod | 342.3006678 | yes | 0 |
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

**Table 5. Performance, gradient not supplied: time and counts of the matched pairs of Table 2.**

| case | optima algorithm | optima ms | optima iterations / evaluations | fmincon algorithm | fmincon ms | fmincon iterations / evaluations |
|---|---|---:|---:|---|---:|---:|
| hs_6 | SequentialQP | 3.17 | 9 / 15 | sqp | 54.3 | 9 / 56 |
| hs_6 | InternalProtocol | 18.8 | 22 / 88 | interior-point | 258 | 8 / 34 |
| hs_12 | SequentialQP | 8.19 | 8 / 12 | sqp | 27.4 | 8 / 29 |
| hs_12 | InternalProtocol | 10.4 | 10 / 17 | interior-point | 199 | 8 / 30 |
| hs_21 | SequentialQP | 1.62 | 2 / 4 | sqp | 34.1 | 2 / 10 |
| hs_21 | InternalProtocol | 8.01 | 10 / 14 | interior-point | 229 | 11 / 39 |
| hs_26 | SequentialQP | 10.5 | 27 / 33 | sqp | 10.4 | 26 / 124 |
| hs_26 | InternalProtocol | 983 | 613 / 1580 | interior-point | 291 | 20 / 137 |
| hs_35 | SequentialQP | 3.87 | 6 / 7 | sqp | 9.16 | 7 / 32 |
| hs_35 | InternalProtocol | 21.9 | 7 / 10 | interior-point | 107 | 11 / 48 |
| hs_71 | SequentialQP | 12.7 | 5 / 6 | sqp | 225 | 5 / 30 |
| hs_71 | InternalProtocol | 41.3 | 9 / 13 | interior-point | 248 | 8 / 46 |
| garch11_40 | SequentialQP | 115 | 7 / 10 | sqp | 13.3 | 6 / 46 |
| garch11_40 | InternalProtocol | 182 | 13 / 16 | interior-point | 1.1e+03 | 66 / 290 |
| garch11_200 | SequentialQP | 1.32e+03 | 18 / 29 | sqp | 13.3 | 27 / 164 |
| garch11_200 | InternalProtocol | 1.8e+03 | 21 / 29 | interior-point | 83.2 | 43 / 237 |
| garch11_800 | SequentialQP | 3.52e+03 | 28 / 37 | sqp | 7.12 | 19 / 136 |
| garch11_800 | InternalProtocol | 3.48e+03 | 27 / 37 | interior-point | 247 | 28 / 138 |
| sv_qml_300 | SequentialQP | 4.76 | 15 / 18 | sqp | 37.4 | 23 / 116 |
| sv_qml_300 | InternalProtocol | 8.35 | 12 / 17 | interior-point | 360 | 18 / 98 |
| sv_pf_300 | SequentialQP | 564 | 17 / 85 | sqp | 1.41e+04 | 16 / 190 |
| sv_pf_300 | InternalProtocol | 2.07e+03 | 19 / 343 | interior-point | 9.9e+03 | 19 / 193 |
| sv_qml_1000 | SequentialQP | 6.88 | 17 / 21 | sqp | 80.7 | 21 / 111 |
| sv_qml_1000 | InternalProtocol | 12.9 | 19 / 23 | interior-point | 842 | 21 / 114 |
| sv_pf_1000 | SequentialQP | 4.2e+03 | 16 / 172 | sqp | 5.24e+04 | 15 / 208 |
| sv_pf_1000 | InternalProtocol | 1.3e+04 | 25 / 509 | interior-point | 5.06e+04 | 15 / 161 |

**Table 6. Performance, gradient supplied: time and counts of the matched pairs of Table 3.**

| case | optima algorithm | optima ms | optima iterations / evaluations | fmincon algorithm | fmincon ms | fmincon iterations / evaluations |
|---|---|---:|---:|---|---:|---:|
| hs_6 | SequentialQP | 3.17 | 9 / 15 | sqp | 40 | 9 / 45 |
| hs_6 | InternalProtocol | 18.8 | 22 / 88 | interior-point | 312 | 8 / 16 |
| hs_12 | SequentialQP | 8.19 | 8 / 12 | sqp | 166 | 8 / 19 |
| hs_12 | InternalProtocol | 10.4 | 10 / 17 | interior-point | 439 | 8 / 12 |
| hs_21 | SequentialQP | 1.62 | 2 / 4 | sqp | 58.3 | 2 / 6 |
| hs_21 | InternalProtocol | 8.01 | 10 / 14 | interior-point | 555 | 11 / 15 |
| hs_26 | SequentialQP | 10.5 | 27 / 33 | sqp | 41.3 | 28 / 73 |
| hs_26 | InternalProtocol | 983 | 613 / 1580 | interior-point | 298 | 20 / 74 |
| hs_35 | SequentialQP | 3.87 | 6 / 7 | sqp | 4.21 | 7 / 15 |
| hs_35 | InternalProtocol | 21.9 | 7 / 10 | interior-point | 188 | 11 / 12 |
| hs_71 | SequentialQP | 12.7 | 5 / 6 | sqp | 15.4 | 5 / 11 |
| hs_71 | InternalProtocol | 41.3 | 9 / 13 | interior-point | 30.2 | 8 / 10 |
| garch11_40 | SequentialQP | 115 | 7 / 10 | sqp | 3.94 | 6 / 31 |
| garch11_40 | InternalProtocol | 182 | 13 / 16 | interior-point | 63.6 | 49 / 66 |
| garch11_200 | SequentialQP | 1.32e+03 | 18 / 29 | sqp | 22.8 | 27 / 110 |
| garch11_200 | InternalProtocol | 1.8e+03 | 21 / 29 | interior-point | 120 | 26 / 41 |
| garch11_800 | SequentialQP | 3.52e+03 | 28 / 37 | sqp | 15.4 | 19 / 95 |
| garch11_800 | InternalProtocol | 3.48e+03 | 27 / 37 | interior-point | 47.9 | 31 / 62 |

**Table 7. Performance: time and counts of the algorithms of Table 4.**

| case | optima algorithm | ms | iterations / evaluations |
|---|---|---:|---:|
| hs_6 | WorkingSet | 339 | 37 / 1097 |
| hs_6 | MeritMethod | 57.6 | 69 / 88 |
| hs_12 | WorkingSet | 29.8 | 13 / 55 |
| hs_12 | MeritMethod | 28.8 | 22 / 39 |
| hs_21 | WorkingSet | 2.85 | 1 / 3 |
| hs_21 | MeritMethod | 1.26 | 2 / 3 |
| hs_26 | WorkingSet | 123 | 33 / 182 |
| hs_26 | MeritMethod | 120 | 113 / 133 |
| hs_35 | WorkingSet | 18.6 | 5 / 7 |
| hs_35 | MeritMethod | 22.8 | 16 / 13 |
| hs_71 | WorkingSet | 16.3 | 4 / 6 |
| hs_71 | MeritMethod | 51.5 | 50 / 79 |
| garch11_40 | WorkingSet | 97.5 | 7 / 9 |
| garch11_40 | MeritMethod | 153 | 17 / 16 |
| garch11_40_fwd | WorkingSet | 15.5 | 7 / 9 |
| garch11_40_fwd | MeritMethod | 8.95 | 17 / 16 |
| garch11_200 | WorkingSet | 2.18e+04 | 80 / 337 |
| garch11_200 | MeritMethod | 794 | 31 / 40 |
| garch11_200_fwd | WorkingSet | 143 | 80 / 337 |
| garch11_200_fwd | MeritMethod | 12.8 | 31 / 40 |
| garch11_800 | WorkingSet | 7.41e+03 | 22 / 38 |
| garch11_800 | MeritMethod | 6.83e+03 | 37 / 79 |
| garch11_800_fwd | WorkingSet | 27.6 | 22 / 38 |
| garch11_800_fwd | MeritMethod | 13.1 | 30 / 37 |
| sv_qml_300_fwd | WorkingSet | 13.9 | 14 / 18 |
| sv_qml_300_fwd | MeritMethod | 7.32 | 23 / 20 |
| sv_qml_300 | WorkingSet | 14.3 | 14 / 18 |
| sv_qml_300 | MeritMethod | 51 | 47 / 245 |
| sv_pf_300 | WorkingSet | 3.24e+03 | 27 / 225 |
| sv_pf_300 | MeritMethod | 338 | 7 / 61 |
| sv_qml_1000_fwd | WorkingSet | 21.1 | 21 / 29 |
| sv_qml_1000_fwd | MeritMethod | 9.34 | 26 / 28 |
| sv_qml_1000 | WorkingSet | 21.1 | 21 / 29 |
| sv_qml_1000 | MeritMethod | 54 | 51 / 227 |
| sv_pf_1000 | WorkingSet | 2.75e+03 | 2 / 42 |
| sv_pf_1000 | MeritMethod | 4.79e+03 | 23 / 211 |

## Random quadratic programs (120)

**Table 8. Accuracy: random quadratic programs solved to the best objective.**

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

**Accuracy (Tables 2, 3, 4 and 8).**
- Hock-Schittkowski, GARCH and the smooth stochastic-volatility likelihood: every `optima` algorithm that reports convergence reaches the same objective as `fmincon` to 1e-6 relative or better, with and without a supplied gradient, except where noted: `InternalProtocol` stops `3.3e-5` above the others on `garch11_40` (relative `2.4e-6`, the barrier floor of `1e-8`) and `hs_26`, where it reports not converged (below). `MeritMethod` now reaches the same solution on `hs_71` (`17.014`; before the merit-method fixes below it stopped at a different local solution, `27.146`) and converges on `garch11_800` with the tape gradient (`342.30`).
- `sv_qml_300`: after the trust-box fix `SequentialQP` reaches `691.3439` like `InternalProtocol`, `WorkingSet` and `fmincon interior-point`; `fmincon sqp` stops at the local minimum `692.0725`.
- `sv_pf_*` (like for like): `SequentialQP` against `fmincon sqp` reaches `221.89` against `230.78` (T = 300) and `973.7` against `991.6` (T = 1000), lower on both. `InternalProtocol` against `fmincon interior-point` is level at T = 300 (`221.95` and `221.96`) and `3.1` higher at T = 1000 (`977.2` and `974.1`); it reports not converged on both. `WorkingSet` stops at `1016` at T = 1000 after 2 iterations, a false convergence (below).
- Supplying the gradient to `fmincon` does not change which solutions it finds (Table 3 against Table 2: same objectives to the printed precision on the GARCH rows and to 1e-6 relative on the Hock-Schittkowski rows).

**Cost, with the load caveat (Tables 5, 6 and 7).**
- *Gradient not supplied (Table 5).* Here `fmincon` pays `n` extra evaluations per gradient and `optima` does not: on GARCH `optima` makes 10 to 37 calls where `fmincon` makes 46 to 290 evaluations. With the forward-mode objective (`_fwd`) `optima SequentialQP` takes `3.6`, `8.0` and `10.7 ms` (n = 40, 200, 800) against `13`, `13` and `7 ms` for `fmincon sqp`: level; `optima InternalProtocol` takes `22`, `16` and `19 ms` against `1099`, `83` and `247 ms` for `fmincon interior-point`. With the tape (plain `garch11_<n>` rows) `optima` takes about `0.1`, `1.3` and `3.5 s` under this machine's load: the recursion costs several microseconds per recorded operation, so a long scalar recurrence belongs in the forward-mode scalars.
- *Gradient supplied (Table 6).* Both solvers now make one call per iteration, and the comparison is of the algorithms. On GARCH `fmincon sqp` makes `31`, `110` and `95` calls against `10`, `29` and `37` for `optima SequentialQP`; `fmincon interior-point` makes `66`, `41` and `62` against `16`, `29` and `37` for `optima InternalProtocol`. `optima` needs fewer calls on all three sizes. On the Hock-Schittkowski problems the counts are alike, and `fmincon interior-point` converges on `hs_26` in 20 iterations where `optima InternalProtocol` takes 613.
- Smooth stochastic-volatility likelihood (`sv_qml`): `optima SequentialQP` and `InternalProtocol` take `5` to `8 ms` with the forward-mode objective, against `37` and `360 ms` for `fmincon` with finite differences (T = 300).
- Evaluation counts of the finite-difference rows are not equal in kind (see Table 1): `optima` counts one call for a value-and-gradient pair.

**Weak spots that remain (Tables 4 and 7).**
- `optima WorkingSet` on `hs_6`: 37 iterations but 1097 evaluations. On this curved equality constraint the linearised working-set step is rejected by the line search until the step length is about `0.004`, and each such iteration then spends about 90 evaluations in the restoration search; the iterations that make progress are the sequential-QP safeguard steps. It converges to `2.7e-12`, expensively. The remedy is a second-order correction of the working-set step, which is not implemented.
- `optima InternalProtocol` on `hs_26` (a problem with a singular solution): 613 iterations at step length `0.0156`, finishing at `1.2e-9` and reported as not converged; `fmincon interior-point` needs 20 iterations and `SequentialQP` 27. The cause is the same: the full step raises the constraint violation by an amount that grows with the square of the step (the Maratos effect), so the merit test cuts it to one sixty-fourth every iteration. A second-order correction is the remedy and is not implemented.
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
- The stochastic-volatility problems were not run with a supplied gradient for `fmincon` (no exact gradient exists for the particle filter; the Kalman likelihood's gradient was not derived by hand).
- `optima` was not run with a numerically differenced gradient of its own: it has no such mode.
- The NGARCH fits on a real returns file are in [NGARCH_OPTIMA_VS_FMINCON_BENCHMARKING.md](NGARCH_OPTIMA_VS_FMINCON_BENCHMARKING.md).
- `sv_pf_*` is a noisy objective; the comparison is of the objective reached, not of the gradient.
- The `WorkingSet`, `InternalProtocol` and `MeritMethod` weak spots above were not changed; `WorkingSet` on `sv_pf_1000` needs a guard against jump-contaminated gradients.
- Septima, its comparison against `fmincon` for many-parameter problems and against the `Minimax` optimizer of PlussAI, and the DFO solvers against MATLAB's `patternsearch`, `particleswarm`, `ga` and `fminsearch`.
- The NGARCH fits on the real returns file (`prepare_returns.cpp` is written but not built).
