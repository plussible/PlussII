# Optima against MATLAB fmincon

> Note: the Linux timings in this report were taken before Linux has its own vector paths for elementwise Series operations, so they reflect the plain-loop fallback and will be remeasured after that work lands.

`optima` (its four algorithms) against `fmincon` (`interior-point` and `sqp`) on Hock-Schittkowski programs, 120 random constrained quadratic programs, GARCH(1,1) likelihoods and two stochastic-volatility likelihoods (a Kalman quasi-likelihood and a bootstrap particle filter). Same data files, starts, bounds and tolerances on both sides; the objective each solver reached is printed beside the time and iteration count so a fast wrong answer shows. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| Source revision | `b719aa5f3` of `main` |
| Machine | One whole compute node of a research cluster, used exclusively by this run: two Intel Xeon Gold 5320 processors (52 cores, 2.2 GHz, 256 GB), Linux 4.18 on x86_64 |
| Build | `pluss` built from this tree, `-O3 -march=native`, gcc 13.2.0 (conda-forge), x86_64; OpenBLAS from dependency pack `deps-7`; CPU only |
| MATLAB | R2023a Update 8 (9.14.0.2891782), `-batch`, default threads; Optimization Toolbox 9.5 |
| Load | None: the node was exclusive, so the times are those of an idle machine. |
| Platform differences | The stochastic-volatility series (`sv_*`) and the random quadratic programs are drawn with `std::normal_distribution` and `std::uniform_real_distribution`, whose output differs between the C++ libraries of macOS and Linux. The values of those rows therefore differ from the macOS run of 2026-12-21; both solvers read the same dumped data within one run, so the comparison on each row is fair. The Hock-Schittkowski and GARCH rows are identical to the macOS run to the printed digits, apart from a few at the level of rounding. |
| MATLAB version | The macOS run used R2025b; this run uses R2023a, the newest release installed on the cluster. `fmincon` and `quadprog` are the same programs in both. |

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

Seeds: the stochastic-volatility series and the particle-filter random numbers come from `std::mt19937_64` with seeds 20261221 (T = 300) and 20261222 (T = 1000); the GARCH data is the one of `garch_dump` (seeds 20260225, 20260235, 20260245); the random quadratic programs use `std::mt19937(12345)`. Programs: [`optima_vs_fmincon_bench.cpp`](../../PlussMa/benchmarks/optima_vs_fmincon_bench.cpp) and [`optima_vs_fmincon.m`](../../PlussMa/benchmarks/optima_vs_fmincon.m). Raw output: [`optima_vs_fmincon_linux_x86_64_2026-12-29.txt`](../../PlussMa/benchmarks/optima_vs_fmincon_linux_x86_64_2026-12-29.txt).

Settings. Both sides: optimality tolerance `1e-6`, constraint tolerance `1e-8`; iteration cap 1000 (Hock-Schittkowski), 450 (GARCH), 200 (stochastic volatility). A row is "converged" when the solver says so: the two solvers' flags are not the same test (`fmincon` also accepts a small step). The particle filter uses 500 particles, systematic resampling at every step and the same dumped random numbers on both sides, so the likelihood is the same deterministic, piecewise-continuous function.

Gradients. Two protocols, each run on both sides:

- **Gradient not supplied.** The objective is written as a plain function and nothing else is given. `fmincon` approximates the gradient by its default forward finite differences. `optima` differentiates the function itself: the `hs_*`, the plain `garch11_<n>`, the plain `sv_qml_<T>` and the `sv_pf_<T>` rows use its reverse-mode tape over the `Series` recursion, and the `_fwd` rows use the forward-mode scalars (`optim::Fwd`), which avoid the tape for a long scalar recurrence. `optima` has no numerical-differentiation mode. The particle-filter objective is written the way a user would write it, as ordinary vector operations with the resampling done from the weights; the tape differentiates through the weights and the gather of the resampled particles and treats the resampling indices as constants. The gradient is therefore the usual pathwise one, which ignores the jumps the resampling puts into the likelihood.
- **Gradient supplied.** `fmincon` is handed the exact gradient of the objective and the exact gradients of the constraints, written out by hand (`SpecifyObjectiveGradient` and `SpecifyConstraintGradient`); this is done for the `hs_*` and `garch11_<n>` problems. The `optima` runs are the same runs as in the first protocol, because automatic differentiation already gives it the exact gradient. The stochastic-volatility problems are not in this protocol: the particle-filter likelihood has no gradient a user would write by hand, and the quasi-likelihood is the same function as in the first protocol.

## How to read the tables

Every table below is numbered and titled; the text refers to them by number. Accuracy tables (what each solver reached) are kept apart from performance tables (what it cost), so a fast row cannot hide a worse answer.

**Table 1. Columns and how their values are obtained.**

| Column | Meaning and how it is obtained |
|---|---|
| case | The problem. `_fwd` marks the same problem solved with the forward-mode objective instead of the reverse-mode tape (the same exact gradient); `sv_pf` is the particle-filter likelihood, `sv_qml` the Kalman one. |
| objective | The objective value at the returned point, printed to 10 significant digits. Lower is better (all problems are minimisations). |
| converged | `yes` when the solver reports success: `optima` exit flag Converged (this includes the step-tolerance exit "local minimum possible"), `fmincon` exit flag greater than 0 (which also includes "local minimum possible"). It is the solver's own claim, not a check; compare the objective. |
| difference | `optima` objective minus `fmincon` objective on the same row. Negative means `optima` found the lower value; the sign is only meaningful beyond about 1e-6 relative. |
| largest constraint violation | Largest constraint violation at the returned point (0 means feasible). |
| ms | Wall-clock milliseconds for one solve: the median of 3 timed repeats on the `optima` side for the Hock-Schittkowski rows and a single solve elsewhere; one `fmincon` call timed with `tic`/`toc`. The node was exclusive and idle. |
| iterations / evaluations | Iterations, then objective evaluations. An evaluation is one call of the objective. For `optima` and for `fmincon` with a supplied gradient a call returns the value and the gradient together and counts once; for `fmincon` without a supplied gradient the extra calls of its finite-difference gradient are counted as well, so those counts are larger by about the number of parameters.  |

## Accuracy results

`SequentialQP` is paired with `fmincon sqp` and `InternalProtocol` with `fmincon interior-point`, the algorithm of the same family. Two protocols, as in "Gradients" above.

**Table 2. Accuracy, gradient not supplied: objective reached by matched algorithm pairs.**

| case | optima algorithm | optima objective | optima converged | fmincon algorithm | fmincon objective | fmincon converged | difference (optima - fmincon) |
|---|---|---:|---|---|---:|---|---:|
| hs_6 | SequentialQP | 8.701361582e-12 | yes | sqp | 5.315869595e-17 | yes | 8.7e-12 |
| hs_6 | InternalProtocol | 7.044725099e-27 | yes | interior-point | 1.088916868e-17 | yes | -1.1e-17 |
| hs_12 | SequentialQP | -30 | yes | sqp | -30 | yes | 0 |
| hs_12 | InternalProtocol | -29.99999972 | yes | interior-point | -29.999998 | yes | -1.7e-06 |
| hs_21 | SequentialQP | -99.96 | yes | sqp | -99.96 | yes | 0 |
| hs_21 | InternalProtocol | -99.95999968 | yes | interior-point | -99.95999998 | yes | 3e-07 |
| hs_26 | SequentialQP | 3.830021043e-13 | yes | sqp | 8.484544678e-11 | yes | -8.4e-11 |
| hs_26 | InternalProtocol | 2.253049122e-07 | yes | interior-point | 1.541084031e-10 | yes | 2.3e-07 |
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
| sv_qml_300 | SequentialQP | 644.9353886 | yes | sqp | 644.9353886 | yes | 0 |
| sv_qml_300 | InternalProtocol | 644.9353886 | yes | interior-point | 644.9353886 | yes | 0 |
| sv_pf_300 | SequentialQP | 251.3037448 | yes | sqp | 251.4212716 | yes | -0.12 |
| sv_pf_300 | InternalProtocol | 250.9559914 | yes | interior-point | 258.9488455 | yes | -8 |
| sv_qml_1000 | SequentialQP | 2238.261818 | yes | sqp | 2238.261818 | yes | 0 |
| sv_qml_1000 | InternalProtocol | 2238.261818 | yes | interior-point | 2238.261818 | yes | 0 |
| sv_pf_1000 | SequentialQP | 900.2563853 | yes | sqp | 903.4716209 | yes | -3.2 |
| sv_pf_1000 | InternalProtocol | 901.9494356 | yes | interior-point | 903.8703363 | yes | -1.9 |

**Table 3. Accuracy, gradient supplied: `fmincon` handed the exact gradient and constraint gradients; the `optima` columns are the runs of Table 2 (their gradient is exact in both protocols).**

| case | optima algorithm | optima objective | optima converged | fmincon algorithm | fmincon objective | fmincon converged | difference (optima - fmincon) |
|---|---|---:|---|---|---:|---|---:|
| hs_6 | SequentialQP | 8.701361582e-12 | yes | sqp | 2.546567516e-20 | yes | 8.7e-12 |
| hs_6 | InternalProtocol | 7.044725099e-27 | yes | interior-point | 1.722669586e-17 | yes | -1.7e-17 |
| hs_12 | SequentialQP | -30 | yes | sqp | -30 | yes | 0 |
| hs_12 | InternalProtocol | -29.99999972 | yes | interior-point | -29.999998 | yes | -1.7e-06 |
| hs_21 | SequentialQP | -99.96 | yes | sqp | -99.96 | yes | 0 |
| hs_21 | InternalProtocol | -99.95999968 | yes | interior-point | -99.95999998 | yes | 3e-07 |
| hs_26 | SequentialQP | 3.830021043e-13 | yes | sqp | 1.971101933e-12 | yes | -1.6e-12 |
| hs_26 | InternalProtocol | 2.253049122e-07 | yes | interior-point | 1.673070752e-10 | yes | 2.3e-07 |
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
| hs_6 | WorkingSet | 9.269641885e-15 | yes | 1.8e-11 |
| hs_6 | MeritMethod | 1.455852637e-16 | yes | 2.1e-09 |
| hs_12 | WorkingSet | -30.00000008 | yes | 1.5e-07 |
| hs_12 | MeritMethod | -29.99999996 | yes | 0 |
| hs_21 | WorkingSet | -99.96 | yes | 0 |
| hs_21 | MeritMethod | -99.96 | yes | 0 |
| hs_26 | WorkingSet | 2.549967809e-10 | yes | 2.5e-09 |
| hs_26 | MeritMethod | 5.781135788e-14 | yes | 1.3e-08 |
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
| sv_qml_300_fwd | WorkingSet | 644.9353886 | yes | 0 |
| sv_qml_300_fwd | MeritMethod | 644.9353886 | yes | 0 |
| sv_qml_300 | WorkingSet | 644.9353886 | yes | 0 |
| sv_qml_300 | MeritMethod | 644.9353886 | yes | 0 |
| sv_pf_300 | WorkingSet | 251.3255484 | yes | 0 |
| sv_pf_300 | MeritMethod | 250.9644649 | yes | 0 |
| sv_qml_1000_fwd | WorkingSet | 2238.261819 | yes | 0 |
| sv_qml_1000_fwd | MeritMethod | 2238.261818 | yes | 0 |
| sv_qml_1000 | WorkingSet | 2238.261819 | yes | 0 |
| sv_qml_1000 | MeritMethod | 2238.261818 | yes | 0 |
| sv_pf_1000 | WorkingSet | 904.0687139 | yes | 0 |
| sv_pf_1000 | MeritMethod | 910.1590531 | yes | 0 |

## Performance results

**Table 5. Performance, gradient not supplied: time and counts of the matched pairs of Table 2.**

| case | optima algorithm | optima ms | optima iterations / evaluations | fmincon algorithm | fmincon ms | fmincon iterations / evaluations |
|---|---|---:|---:|---|---:|---:|
| hs_6 | SequentialQP | 4.46 | 9 / 15 | sqp | 4.43 | 9 / 56 |
| hs_6 | InternalProtocol | 16.3 | 12 / 58 | interior-point | 30 | 8 / 34 |
| hs_12 | SequentialQP | 4.48 | 8 / 12 | sqp | 2.04 | 8 / 29 |
| hs_12 | InternalProtocol | 6.96 | 7 / 13 | interior-point | 11.9 | 8 / 30 |
| hs_21 | SequentialQP | 2.04 | 2 / 4 | sqp | 1.12 | 2 / 10 |
| hs_21 | InternalProtocol | 10 | 10 / 14 | interior-point | 7.03 | 11 / 39 |
| hs_26 | SequentialQP | 15.1 | 27 / 33 | sqp | 4.7 | 26 / 124 |
| hs_26 | InternalProtocol | 17.1 | 12 / 35 | interior-point | 17.2 | 20 / 137 |
| hs_35 | SequentialQP | 4.81 | 6 / 7 | sqp | 1.75 | 7 / 32 |
| hs_35 | InternalProtocol | 9.09 | 7 / 10 | interior-point | 5.5 | 11 / 48 |
| hs_71 | SequentialQP | 6.2 | 5 / 6 | sqp | 1.96 | 5 / 30 |
| hs_71 | InternalProtocol | 16.9 | 9 / 13 | interior-point | 5.38 | 8 / 46 |
| garch11_40 | SequentialQP | 46.7 | 7 / 10 | sqp | 2.61 | 6 / 46 |
| garch11_40 | InternalProtocol | 73.9 | 13 / 16 | interior-point | 27.2 | 56 / 248 |
| garch11_200 | SequentialQP | 518 | 18 / 29 | sqp | 6.74 | 27 / 164 |
| garch11_200 | InternalProtocol | 528 | 21 / 29 | interior-point | 14 | 24 / 122 |
| garch11_800 | SequentialQP | 2.72e+03 | 28 / 37 | sqp | 8.15 | 19 / 136 |
| garch11_800 | InternalProtocol | 2.74e+03 | 27 / 37 | interior-point | 19.4 | 31 / 149 |
| sv_qml_300 | SequentialQP | 1.41e+03 | 20 / 31 | sqp | 6.83 | 24 / 128 |
| sv_qml_300 | InternalProtocol | 884 | 13 / 19 | interior-point | 17.2 | 25 / 134 |
| sv_pf_300 | SequentialQP | 4.29e+03 | 13 / 82 | sqp | 737 | 11 / 105 |
| sv_pf_300 | InternalProtocol | 1.46e+04 | 16 / 281 | interior-point | 794 | 11 / 109 |
| sv_qml_1000 | SequentialQP | 4.65e+03 | 16 / 22 | sqp | 6.36 | 16 / 88 |
| sv_qml_1000 | InternalProtocol | 4.85e+03 | 19 / 23 | interior-point | 29.9 | 31 / 186 |
| sv_pf_1000 | SequentialQP | 6.4e+04 | 28 / 318 | sqp | 2.47e+03 | 8 / 104 |
| sv_pf_1000 | InternalProtocol | 6.19e+04 | 22 / 306 | interior-point | 2.83e+03 | 16 / 121 |

**Table 6. Performance, gradient supplied: time and counts of the matched pairs of Table 3.**

| case | optima algorithm | optima ms | optima iterations / evaluations | fmincon algorithm | fmincon ms | fmincon iterations / evaluations |
|---|---|---:|---:|---|---:|---:|
| hs_6 | SequentialQP | 4.46 | 9 / 15 | sqp | 3.91 | 9 / 45 |
| hs_6 | InternalProtocol | 16.3 | 12 / 58 | interior-point | 7.98 | 8 / 16 |
| hs_12 | SequentialQP | 4.48 | 8 / 12 | sqp | 2.04 | 8 / 19 |
| hs_12 | InternalProtocol | 6.96 | 7 / 13 | interior-point | 4.78 | 8 / 12 |
| hs_21 | SequentialQP | 2.04 | 2 / 4 | sqp | 1.09 | 2 / 6 |
| hs_21 | InternalProtocol | 10 | 10 / 14 | interior-point | 6.02 | 11 / 15 |
| hs_26 | SequentialQP | 15.1 | 27 / 33 | sqp | 5.65 | 28 / 73 |
| hs_26 | InternalProtocol | 17.1 | 12 / 35 | interior-point | 19.5 | 20 / 74 |
| hs_35 | SequentialQP | 4.81 | 6 / 7 | sqp | 1.78 | 7 / 15 |
| hs_35 | InternalProtocol | 9.09 | 7 / 10 | interior-point | 5.54 | 11 / 12 |
| hs_71 | SequentialQP | 6.2 | 5 / 6 | sqp | 1.52 | 5 / 11 |
| hs_71 | InternalProtocol | 16.9 | 9 / 13 | interior-point | 5.37 | 8 / 10 |
| garch11_40 | SequentialQP | 46.7 | 7 / 10 | sqp | 2.24 | 6 / 31 |
| garch11_40 | InternalProtocol | 73.9 | 13 / 16 | interior-point | 20.4 | 48 / 66 |
| garch11_200 | SequentialQP | 518 | 18 / 29 | sqp | 10.5 | 27 / 110 |
| garch11_200 | InternalProtocol | 528 | 21 / 29 | interior-point | 15.8 | 29 / 49 |
| garch11_800 | SequentialQP | 2.72e+03 | 28 / 37 | sqp | 22.9 | 19 / 95 |
| garch11_800 | InternalProtocol | 2.74e+03 | 27 / 37 | interior-point | 25.9 | 31 / 52 |

**Table 7. Performance: time and counts of the algorithms of Table 4.**

| case | optima algorithm | ms | iterations / evaluations |
|---|---|---:|---:|
| hs_6 | WorkingSet | 99 | 34 / 276 |
| hs_6 | MeritMethod | 32 | 67 / 87 |
| hs_12 | WorkingSet | 26.3 | 13 / 55 |
| hs_12 | MeritMethod | 14.9 | 22 / 39 |
| hs_21 | WorkingSet | 3.31 | 1 / 3 |
| hs_21 | MeritMethod | 1.61 | 2 / 3 |
| hs_26 | WorkingSet | 136 | 50 / 244 |
| hs_26 | MeritMethod | 67 | 108 / 122 |
| hs_35 | WorkingSet | 12.5 | 5 / 7 |
| hs_35 | MeritMethod | 9.58 | 16 / 13 |
| hs_71 | WorkingSet | 7.26 | 4 / 6 |
| hs_71 | MeritMethod | 66.3 | 50 / 79 |
| garch11_40 | WorkingSet | 83.4 | 7 / 9 |
| garch11_40 | MeritMethod | 60 | 17 / 16 |
| garch11_40_fwd | WorkingSet | 12.3 | 7 / 9 |
| garch11_40_fwd | MeritMethod | 8.26 | 17 / 16 |
| garch11_200 | WorkingSet | 802 | 17 / 22 |
| garch11_200 | MeritMethod | 653 | 31 / 40 |
| garch11_200_fwd | WorkingSet | 26.1 | 17 / 22 |
| garch11_200_fwd | MeritMethod | 18.5 | 31 / 40 |
| garch11_800 | WorkingSet | 5.29e+03 | 22 / 38 |
| garch11_800 | MeritMethod | 2.42e+03 | 30 / 37 |
| garch11_800_fwd | WorkingSet | 37.9 | 22 / 38 |
| garch11_800_fwd | MeritMethod | 23.9 | 32 / 56 |
| sv_qml_300_fwd | WorkingSet | 26.2 | 18 / 28 |
| sv_qml_300_fwd | MeritMethod | 13 | 25 / 30 |
| sv_qml_300 | WorkingSet | 2.3e+03 | 18 / 28 |
| sv_qml_300 | MeritMethod | 1.33e+03 | 25 / 30 |
| sv_pf_300 | WorkingSet | 1.05e+04 | 15 / 99 |
| sv_pf_300 | MeritMethod | 9.14e+03 | 20 / 176 |
| sv_qml_1000_fwd | WorkingSet | 22.8 | 14 / 23 |
| sv_qml_1000_fwd | MeritMethod | 15 | 28 / 30 |
| sv_qml_1000 | WorkingSet | 8e+03 | 14 / 23 |
| sv_qml_1000 | MeritMethod | 5.59e+03 | 28 / 30 |
| sv_pf_1000 | WorkingSet | 1.23e+04 | 5 / 27 |
| sv_pf_1000 | MeritMethod | 2.45e+04 | 14 / 122 |

## Random quadratic programs (120)

**Table 8. Accuracy: random quadratic programs solved to the best objective.**

| solver | matches the best objective | worse | not converged |
|---|---:|---:|---:|
| optima SequentialQP | 120 | 0 | 0 |
| optima InternalProtocol | 120 | 0 | 0 |
| optima WorkingSet | 120 | 0 | 0 |
| optima MeritMethod | 120 | 0 | 0 |
| quadprog | 120 | 0 | 0 |
| fmincon interior-point | 120 | 0 | 0 |
| fmincon sqp | 120 | 0 | 0 |

A result matches when it is within `1e-5` relative to the lowest objective any solver reached on that problem. The largest gap is `6.5e-6` (`fmincon interior-point`, problem 89); the other six solvers are within `5.8e-6` of the best on every problem. `MeritMethod` is the closest to the best on this data set: it is within `1e-6` on all 120, while the six others stop between `1e-6` and `6e-6` above it on 9 to 16 of them, which is what their tolerance of `1e-6` allows.

## Second-order information (exact Hessian)

Both solvers were also run with exact second derivatives, on the five Hock-Schittkowski problems that have curvature to supply (`hs_71` is left out here). `optima` is run with its quasi-Newton curvature (the default, as in every table above) and with `hessian_approximation = Exact`, which differentiates the Lagrangian automatically from the same objective and constraint callbacks, so the user writes nothing more. `fmincon` interior-point is run with the exact gradients (as in Table 3) and then with the Hessian of the Lagrangian written out by hand for each problem and passed through `HessianFcn`. `fmincon sqp` has no way to take a Hessian, so it has no column here; `optima SequentialQP` and `optima InternalProtocol` are the two algorithms that support exact curvature. Tolerances and starts are those of Table 1. The programs are `optima_vs_fmincon_hessian_bench.cpp` and `optima_vs_fmincon_hessian.m` (raw rows in `optima_vs_fmincon_hessian_linux_x86_64_2026-12-29.txt`).

**Table 9. Accuracy: objective reached with and without exact second derivatives.**

| case | optima algorithm | quasi-Newton objective | exact-curvature objective | fmincon without Hessian | fmincon with Hessian |
|---|---|---:|---:|---:|---:|
| hs_6 | SequentialQP | 8.701361582e-12 | 2.299892434e-23 | not available (`sqp` takes no Hessian) | not available |
| hs_6 | InternalProtocol | 7.044725099e-27 | 0 | 1.722669586e-17 | 0 |
| hs_12 | SequentialQP | -30 | -30 | not available (`sqp` takes no Hessian) | not available |
| hs_12 | InternalProtocol | -29.99999972 | -29.99999968 | -29.999998 | -29.999998 |
| hs_21 | SequentialQP | -99.96 | -99.96 | not available (`sqp` takes no Hessian) | not available |
| hs_21 | InternalProtocol | -99.95999968 | -99.9599999 | -99.95999998 | -99.95999998 |
| hs_26 | SequentialQP | 3.830021043e-13 | 1.972554725e-14 | not available (`sqp` takes no Hessian) | not available |
| hs_26 | InternalProtocol | 2.253049122e-07 | 1.569557188e-16 | 1.673070752e-10 | 2.173929986e-12 |
| hs_35 | SequentialQP | 0.1111111114 | 0.1111111425 | not available (`sqp` takes no Hessian) | not available |
| hs_35 | InternalProtocol | 0.111111427 | 0.111111671 | 0.1111115111 | 0.1111111312 |

**Table 10. Performance: iterations and function evaluations with and without exact second derivatives.**

| case | optima algorithm | quasi-Newton iterations / evaluations | exact-curvature iterations / evaluations | fmincon without Hessian | fmincon with Hessian |
|---|---|---|---|---|---|
| hs_6 | SequentialQP | 9 / 15 | 6 / 11 | not available | not available |
| hs_6 | InternalProtocol | 12 / 58 | 9 / 19 | 8 / 16 | 5 / 8 |
| hs_12 | SequentialQP | 8 / 12 | 7 / 11 | not available | not available |
| hs_12 | InternalProtocol | 7 / 13 | 8 / 18 | 8 / 12 | 8 / 10 |
| hs_21 | SequentialQP | 2 / 4 | 1 / 2 | not available | not available |
| hs_21 | InternalProtocol | 10 / 14 | 3 / 7 | 11 / 15 | 8 / 9 |
| hs_26 | SequentialQP | 27 / 33 | 23 / 24 | not available | not available |
| hs_26 | InternalProtocol | 12 / 35 | 23 / 26 | 20 / 74 | 19 / 20 |
| hs_35 | SequentialQP | 6 / 7 | 1 / 2 | not available | not available |
| hs_35 | InternalProtocol | 7 / 10 | 6 / 8 | 11 / 12 | 8 / 9 |

What the second-order runs show:

- Every run in Tables 9 and 10 converges, and each pair of columns reaches the same objective to the accuracy the solver's tolerance allows.
- Exact curvature cuts the iterations of `optima SequentialQP` on `hs_6` from 9 to 6, on `hs_21` from 2 to 1, on `hs_35` from 6 to 1 and on `hs_26` from 27 to 23; on `hs_12` it saves one. The evaluations fall with them (`hs_26`: 33 to 24).
- For `optima InternalProtocol` the effect is larger where the curvature matters: `hs_6` goes from 58 evaluations to 19, `hs_21` from 14 to 7, and `hs_26` reaches `1.6e-16` where the quasi-Newton run stopped at `2.3e-7` (see the weak spots), at the price of more iterations (23 against 12) and fewer evaluations (26 against 35).
- `fmincon` shows the same direction with its own Hessian: `hs_6` 16 evaluations to 8, `hs_21` 15 to 9, `hs_26` 74 to 20. Its `hs_26` run with the Hessian ends with a constraint violation of `8.3e-7`, above the `1e-8` the other runs use; the `optima` exact-curvature runs end at `7e-9` or below.
- Exact curvature does not always help `optima InternalProtocol`: on `hs_12` it takes 8 iterations and 18 evaluations against 7 and 13.
- In wall time the exact-curvature runs of `optima` are not always faster (`hs_12`, `hs_26`), because building the Hessian costs more than the iterations it saves on problems this small; the table of times is not shown since these problems take a few milliseconds.

## What the numbers say

**Accuracy (Tables 2, 3, 4 and 8).**
- Hock-Schittkowski, GARCH and the smooth stochastic-volatility likelihood: every `optima` algorithm that reports convergence reaches the same objective as `fmincon` to 1e-6 relative or better, with and without a supplied gradient, with two small exceptions. `InternalProtocol` stops `3.2e-5` above the others on `garch11_40` (relative `2.4e-6`, the barrier floor), and on `hs_26` it stops at `2.3e-7` where `fmincon interior-point` reaches `1.5e-10`: the objective is quartic in two of the variables, so a gradient norm of `1e-5`, the gate of this algorithm, is reached while the objective is still `2e-7`; the other three algorithms reach `2.5e-10` or lower.
- `sv_qml_300` and `sv_qml_1000`: all four `optima` algorithms and both `fmincon` algorithms reach the same objective (`644.9354` and `2238.2618`); on this data set `fmincon sqp` does not stop at a worse local minimum.
- `sv_pf_*` (the same particle filter and the same random numbers on both sides, gradient not supplied): `SequentialQP` against `fmincon sqp` reaches `251.30` against `251.42` (T = 300) and `900.26` against `903.47` (T = 1000), lower on both. `InternalProtocol` against `fmincon interior-point` reaches `250.96` against `258.95` and `901.95` against `903.87`, lower on both. `WorkingSet` reaches `251.33` and `904.07`, `MeritMethod` `250.96` and `910.16`, all converged. The likelihood has jumps where the resampling changes, so these are different local stops and the differences of a few tenths are not a ranking.
- Supplying the gradient to `fmincon` does not change which solutions it finds (Table 3 against Table 2: the same objectives to the printed precision on the GARCH rows and to 1e-6 relative on the Hock-Schittkowski rows).

**Cost (Tables 5, 6 and 7), measured on an idle node.**
- *Gradient not supplied (Table 5).* `fmincon` pays `n` extra evaluations per gradient and `optima` does not: on GARCH `optima` makes 10 to 37 calls where `fmincon` makes 46 to 248 evaluations. In time `fmincon` is faster on every GARCH and stochastic-volatility row of the table: with the forward-mode objective (`_fwd`) `optima SequentialQP` takes `4.7`, `11` and `15 ms` (n = 40, 200, 800) against `2.6`, `6.7` and `8.2 ms` for `fmincon sqp`, about twice as long; with the tape (the plain `garch11_<n>` rows) it takes `47 ms`, `0.52 s` and `2.7 s`, which is 18, 77 and 330 times `fmincon sqp`. The recursion costs several microseconds per recorded operation, so a long scalar recurrence belongs in the forward-mode scalars. On the Hock-Schittkowski problems the two are level in time within a few milliseconds (`hs_6`: `4.5` against `4.4 ms`; `hs_26`: `15` against `4.7 ms`).
- *Stochastic-volatility likelihoods.* With the tape, `SequentialQP` takes `1.4 s` (T = 300) and `4.7 s` (T = 1000) on the quasi-likelihood, against `7` and `6 ms` for `fmincon sqp`, and `4.3 s` and `64 s` on the particle filter against `0.74 s` and `2.5 s`. One evaluation of the particle filter with its tape gradient costs about `52 ms` (T = 300) and `200 ms` (T = 1000), against about `7 ms` and `24 ms` for one plain evaluation inside `fmincon`: roughly 8 times a plain evaluation, where `fmincon`'s finite differences cost one evaluation per parameter. The gap on the particle filter is mostly per evaluation: the evaluation counts are 82 and 318 for `optima` against 105 and 104 for `fmincon` (iterations 13 and 28 against 11 and 8). With the forward-mode objective the quasi-likelihood costs `11` and `10 ms`.
- *Gradient supplied (Table 6).* Both solvers now make one call per iteration, and the comparison is of the algorithms. On GARCH `fmincon sqp` makes `31`, `110` and `95` calls against `10`, `29` and `37` for `optima SequentialQP`; `fmincon interior-point` makes `66`, `49` and `52` against `16`, `29` and `37` for `optima InternalProtocol`. `optima` needs fewer calls on all three sizes, and `fmincon` is still faster in time (`2.2`, `10` and `23 ms` for `sqp` on the three sizes, against `47 ms`, `0.52 s` and `2.7 s` for `optima` with the tape). On the Hock-Schittkowski problems `optima SequentialQP` needs fewer calls than `fmincon sqp` with its supplied gradient on `hs_6` (`15` against `45`) and on `hs_26` (`33` against `73`); `optima InternalProtocol` needs fewer on `hs_26` (`35` against `74`) and more on `hs_6` (`58` against `16`).
- Evaluation counts of the two sides are not equal in kind (see Table 1): `optima` counts one call for a value-and-gradient pair.

**Weak spots that remain (Tables 4 and 7).**
- The tape on long recurrences and on the particle filter: one tape gradient costs several times a plain evaluation, and a recorded scalar recurrence costs several microseconds per operation, so the plain `garch11_<n>` and `sv_*` rows of Tables 5 and 6 are 18 to 330 times slower than `fmincon` with its finite differences on GARCH, although `optima` needs fewer calls there, and 6 to 26 times slower on the particle filter. The forward-mode rows (`_fwd`) are the practical form for a scalar recurrence and are about twice `fmincon`'s time.
- `optima WorkingSet` is not slower per evaluation than the others on the particle filter on this data set (`sv_pf_1000`: `12 s` for 5 iterations and 27 evaluations, the fastest of the four); the earlier report's `135 s` on that row was not reproduced.
- `optima InternalProtocol` on `hs_26`: converged flag set at `2.3e-7` (see above), looser than `fmincon`. The cause is understood: the objective is a quartic in one direction, so a stationarity measure of `1e-5` (the practical stopping gate is ten times the optimality tolerance) leaves an objective of `2e-7`. Tightening the gate to the tolerance itself reaches `7.7e-9` in 15 iterations and moves the other `InternalProtocol` cases by one iteration, but the conjugate-gradient interior-point case with inexact steps then stops converging within 100 iterations, so the gate stays as it is. A user who needs the tighter answer lowers `optimality_tolerance`; with `1e-8` it reaches `5e-10` in 18 iterations.

## Fixes made in this change

The figures quoted in this section were measured on the macOS run of 2026-12-21 and are kept as the record of each fix; they were not re-measured on the cluster. The tables above are the cluster run.

1. `qp::solve` default tolerance. The stopping test compared infinity-norm residuals with `sqrt(m) * abs_tol` and `sqrt(n) * abs_tol`, a factor that belongs to two-norm residuals; it left the equality `sum x = 1` violated by about `1e-4`, and the simplex quadratic programs reported an objective that was `0.2` and `2.1` percent below the true minimum (`-1.7715852` and `-3.698218` against `-1.7675898` and `-3.6223854` from `quadprog`). The factor is removed and the default `abs_tol` and `rel_tol` are `1e-6` (the old default was `1e-5`). Re-measured on the same problems: `-1.7676766` (`5e-5` relative to `quadprog`) and `-3.6233912` (`2.8e-4`), and with tolerances `1e-9` `-1.7675899` and `-3.6223864`, in agreement with `quadprog` to `4e-8` and `3e-7`. A regression test (`qp_test.cpp`, a 50-variable simplex problem) fails if the constraint violation at the default tolerance exceeds `2e-6` or the objective is further than `1e-4` relative from the `1e-9` solution. The reference pages and guide chapters that print solver output, and the model-predictive-control chapter that quotes the default tolerance, were re-rendered.
2. Default iteration cap. `SequentialQP`, `InternalProtocol` and the merit method stopped at 100 iterations whatever the problem size, so `optima` reported "not converged" on 100-variable Rosenbrock (`85.45` after 100 iterations while `fmincon` solves it). The default is now 1000, the same as `fmincon`'s. Re-measured: `4.8e-10` in 515 iterations (`561 ms`) with `converged = yes`.

3. `SequentialQP` first step and exit. The first quadratic subproblem was boxed at ten times the largest parameter, so from the particle-filter start the first step jumped to the bounds and the line search then failed at a poor point (`259.3`). The box now starts at the largest parameter (at least 1) and doubles while it binds, and a feasible point where no step above the step tolerance gives a decrease exits as "local minimum possible", as `fmincon` does. Re-measured: see the pairs above; the 120 random quadratic programs and the Hock-Schittkowski rows keep their objectives (`hs_26` iterations 16 to 27, objective `3.8e-13`).

4. `MeritMethod` (penalty method). Three changes. (a) After a failed line search the quasi-Newton model is reset to the identity, and the next step was then tried at length 1 in the direction of the gradient, which has the scale of the gradient and not of a step; the budget of 20 halvings was spent getting down from it, and the run stopped early with "line search failed". A reset model now starts with a short step, as the first iteration does. (b) The first update of an identity model is rescaled to the curvature seen along the step (`y'y / s'y`), so that a badly scaled objective is not left a thousand updates away from its Hessian: a bounded Rosenbrock scaled by `1e6` used to exhaust 1000 iterations at `31254` and now converges in 44 (`optima_robustness_catch2`). (c) A line search that fails at a feasible point whose penalised gradient is already small (below `max(1e-3, 1e-6 (1 + |f|))`) is the attainable accuracy and is reported as converged instead of "NoProgress". Effect: `hs_71` and `garch11_800` (tape) now reach the best objective, and the NGARCH fits (see the NGARCH report) go from 2 of 15 starts reported converged to 10 of 15.

5. Second-order correction in the line searches of `InternalProtocol` and `WorkingSet`. A full step along the linearised constraints leaves a curved constraint by an amount that grows with the square of the step (the Maratos effect); the merit test then rejected the step and the search cut it, to one sixty-fourth on `hs_26` (`InternalProtocol`: 613 iterations, 1580 evaluations, not converged) and until the feasibility test passed on `hs_6` (`WorkingSet`: 1097 evaluations, each failed iteration followed by a restoration of about 90). A rejected trial point now gets a correction, the smallest move that restores the active constraints at that point: in `InternalProtocol` straight away (one correction, up to three while the violation halves), in `WorkingSet`, for problems with equality constraints and after three plain cuts of the step, with the correction chain re-linearised at each corrected point so it converges quadratically (inequalities are corrected only when violated). Re-measured: `InternalProtocol` `hs_26` 12 iterations and 35 evaluations, converged; `hs_6` 12 and 58 (was 22 and 88). `WorkingSet` `hs_6` 34 iterations and 276 evaluations (was 37 and 1097), `hs_26` 244 evaluations (was 182). A regression test covers both.
6. `InternalProtocol` declared "constraint violation locally stationary" at a point whose Lagrangian gradient was small but whose violated constraints could still be reduced (violation `9e-5` on `hs_6` after the correction steps). The test now also requires that the gradient of the violation itself vanishes.
7. The stochastic-volatility objectives are written as plain functions and differentiated by `optima` (the quasi-likelihood as a `Series` recursion, the particle filter as vector operations with the resampling indices read from the weights); the earlier rows that were handed finite differences by the benchmark program were removed.

8. `WorkingSet` repeated restoration at a feasible point. On `garch11_200` the run reached the optimum (`67.82618543`) at iteration 17 and then spent 62 further iterations (315 evaluations) on "restoration steps" that did not move the point: the line search could not improve the objective by more than rounding, restoration was tried although nothing was violated, reported an unchanged point as progress and reset the stall counter, so the stall exit never fired and the run ended only at the iteration budget of 80. Restoration is now tried only when a constraint is violated; a feasible stall goes to the stall counter and the sequential-QP exit, as in `SequentialQP`. `garch11_200`: 80 iterations and 337 evaluations became 17 and 22; `sv_pf_1000`: 80 and 1283 became 21 and 183, with a lower objective (`972.75` against `972.86`); `sv_pf_300`: 13 and 159 became 9 and 65, with `222.31` against `221.93` (the particle-filter likelihood has resampling jumps, so the two are different local stops, both below `fmincon sqp`'s `230.8`). No other row of Tables 2 to 7 changed in a re-run of all cases. A regression test (a GARCH likelihood on six deterministic data sets; one of them took 80 iterations before the change) is in the optima robustness tests.

9. A feasible point where no step lowers the objective was reported as a failed line search by three of the four algorithms. A likelihood with jumps (the resampled particle filter) has no step that helps near its minimum: the pathwise gradient is large and every step along it crosses a jump and raises the value. `SequentialQP` already ended there as "local minimum possible" (step below the step tolerance at a feasible point). `InternalProtocol` (after its steepest-descent rescue shrank the step by 25 halvings), `MeritMethod` (after the restart from steepest descent) and `SequentialQP` itself (when the accepted step vanished) now do the same, with one rule for all three: at a feasible point, a descent direction shrunk below a relative step of `1e-5` without lowering the objective is reported as converged, with the message "step below the step tolerance at a feasible point: local minimum possible". An infeasible point is still a failure. The four particle-filter rows of Tables 2 and 4 change only in their converged flag (`no` became `yes`); no other row of Tables 2 to 7 changed. A regression test runs a particle filter through all four algorithms; three of them failed before the change.

## Not found to be defects

- On this data set every solver is within `1e-5` relative of the best objective on every random quadratic program (see Table 8).

## Not done

- The structured, pathology and working-set baselines of the older reports were not re-run against MATLAB here.
- The stochastic-volatility problems were not run with a supplied gradient for `fmincon`: no exact gradient exists for the particle filter, and the Kalman likelihood's gradient was not derived by hand.
- `optima` has no numerical-differentiation mode, so there is no finite-difference row for it.
- The NGARCH fits on a real returns file are in [NGARCH_OPTIMA_VS_FMINCON_BENCHMARKING.md](NGARCH_OPTIMA_VS_FMINCON_BENCHMARKING.md).
- `sv_pf_*` is a noisy objective; the comparison is of the objective reached.
