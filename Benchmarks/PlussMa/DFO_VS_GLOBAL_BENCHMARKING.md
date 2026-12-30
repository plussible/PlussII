# DFO against the MATLAB global and derivative-free solvers

> Note: the Linux timings in this report were taken before Linux has its own vector paths for elementwise Series operations, so they reflect the plain-loop fallback and will be remeasured after that work lands.

The derivative-free solvers of PlussMa (`DFO`: Nelder-Mead, pattern search, differential evolution, particle swarm) against MATLAB's `fminsearch`, `patternsearch`, `ga` and `particleswarm`, on six bounded test functions with a fixed budget of 20000 function evaluations and five repeats. Septima and Optima are gradient methods and are compared elsewhere ([Septima](SEPTIMA_BENCHMARKING.md), [Optima](OPTIMA_VS_FMINCON_BENCHMARKING.md)).

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| Source revision | `b719aa5f3` of `main` |
| Machine | One whole compute node of a research cluster, used exclusively by this run: two Intel Xeon Gold 5320 processors (52 cores, 2.2 GHz, 256 GB), Linux 4.18 on x86_64 |
| Build | `pluss` built from this tree, `-O3 -march=native`, gcc 13.2.0 (conda-forge), x86_64; OpenBLAS from dependency pack `deps-7`; CPU only, Float64 |
| MATLAB | R2023a Update 8 (9.14.0.2891782), `-batch`, default threads; Optimization Toolbox 9.5 and Global Optimization Toolbox |
| Load | None: the node was exclusive, so the times are those of an idle machine. |
| Release and platform differences | `particleswarm` takes its start through `InitialSwarmMatrix` in R2023a, where the macOS run (R2025b) used `InitialPoints`. The `DFO` starts and seeds are drawn with the standard library's generators, which differ between macOS and Linux, so the `DFO` rows differ from the macOS run of 2026-12-21 within their spread over repeats; the objectives of the MATLAB rows came out the same to the printed digits (their evaluation counts too; only the times differ). |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH
export CXXFLAGS="-march=native"          # the build uses -O3; do not leave the conda -O2 flags in CXXFLAGS
P=<tool folder>/pluss; B="--project . --build-dir <build folder> --release"
$P run $B PlussMa/benchmarks/dfo_vs_global_bench.cpp -- run > dfo.txt
matlab -batch "addpath('PlussMa/benchmarks'); dfo_vs_global('dfo_matlab.jsonl')"
```

Programs: [`dfo_vs_global_bench.cpp`](../../PlussMa/benchmarks/dfo_vs_global_bench.cpp), [`dfo_vs_global.m`](../../PlussMa/benchmarks/dfo_vs_global.m). Raw output (one JSON line per solver, case and repeat): [`dfo_vs_global_linux_x86_64_2026-12-29.txt`](../../PlussMa/benchmarks/dfo_vs_global_linux_x86_64_2026-12-29.txt).

## Problems

**Table 1. The test functions.**

| Case | Function | Box | Minimum |
|---|---|---|---|
| `rastrigin_n` (n = 2, 10) | `10 n + sum x_i^2 - 10 cos(2 pi x_i)`, many regularly spaced local minima | [-5.12, 5.12] | 0 at the origin |
| `ackley_10` | `-20 exp(-0.2 sqrt(mean x^2)) - exp(mean cos(2 pi x)) + 20 + e`, a nearly flat outer region around a deep funnel | [-32.768, 32.768] | 0 at the origin |
| `rosenbrock_10` | the curved valley of ten variables | [-5, 10] | 0 at all ones |
| `abs_sum_10` | `|x_1 - 1| + sum |x_i - x_(i-1)|`, a non-smooth chain with kinks | [-10, 10] | 0 at all ones |
| `sphere_30` | `sum x_i^2` in thirty variables | [-5, 5] | 0 at the origin |

## Settings

Budget: 20000 function evaluations for every solver (the count each solver reports). Population solvers: 100 members (200 for `sphere_30`) and as many generations as the budget allows (`DFO` differential evolution and particle swarm; MATLAB `ga` and `particleswarm`). `DFO` runs with the defaults of its solver except for the population size, the budget and the seed. Five repeats per case: `DFO` seeds 1001 to 1005; MATLAB `rng` 1001 to 1005. Starting points are drawn uniformly in the box, from each side's own random stream (the point is a member of the initial population for `ga` and `particleswarm` and `DFO`, and the start of `fminsearch` and `patternsearch`). MATLAB `fminsearch` has no bounds, so it is run without them; it is the Nelder-Mead reference, not a bounded competitor.

## Settings

Budget: 20000 function evaluations for every solver (the count each solver reports). Population solvers: 100 members (200 for `sphere_30`) and as many generations as the budget allows (`DFO` differential evolution and particle swarm; MATLAB `ga` and `particleswarm`). `DFO` runs with the defaults of its solver except for the population size, the budget and the seed. Five repeats per case: `DFO` seeds 1001 to 1005; MATLAB `rng` 1001 to 1005. Starting points are drawn uniformly in the box, from each side's own random stream (the point is a member of the initial population for `ga` and `particleswarm` and `DFO`, and the start of `fminsearch` and `patternsearch`). MATLAB `fminsearch` has no bounds, so it is run without them; it is the Nelder-Mead reference, not a bounded competitor.

## How to read the tables

Every table is numbered and titled; the text refers to them by number. Accuracy (what each solver reached) and performance (what it cost) are in separate tables.

**Table 2. Columns and how their values are obtained.**

| Column | Meaning and how it is obtained |
|---|---|
| median objective | The median over the five repeats of the objective at the returned point, computed in plain double arithmetic outside the solver. Lower is better; every minimum is 0. A bold value is the lowest median of its case. |
| best, worst | The smallest and largest of the five repeats: the spread over starts and seeds. |
| median evaluations | Median number of objective evaluations the solver reports. A value below 20000 means the solver stopped on its own test before using the budget. |
| median ms | Median wall-clock milliseconds of one solve; the `DFO` objective is called through `Series` operations, which costs more per call than MATLAB's plain arrays, so these times are not a statement about the algorithms. |

## Accuracy results

**Table 3. Accuracy: objective reached at 20000 evaluations, median, best and worst of five repeats.**

| case | solver | median objective | best | worst |
|---|---|---:|---:|---:|
| rastrigin_2 | DFO NelderMead | 24.87 | 7.96 | 49.75 |
| rastrigin_2 | DFO PatternSearch | 7.883e-11 | 7.772e-12 | 1.517e-10 |
| rastrigin_2 | DFO DifferentialEvolution | **1.776e-15** | 0 | 1.776e-15 |
| rastrigin_2 | DFO ParticleSwarm | **1.776e-15** | 0 | 1.776e-15 |
| rastrigin_2 | MATLAB fminsearch (unbounded) | 16.91 | 9.95 | 33.83 |
| rastrigin_2 | MATLAB patternsearch | 1.428e-09 | 2.221e-10 | 1.978e-09 |
| rastrigin_2 | MATLAB ga | 1.131e-08 | 4.302e-10 | 2.863e-08 |
| rastrigin_2 | MATLAB particleswarm | **0** | 0 | 0 |
| rastrigin_10 | DFO NelderMead | 77.61 | 71.64 | 136.3 |
| rastrigin_10 | DFO PatternSearch | **5.522e-10** | 4.467e-10 | 8.29e-10 |
| rastrigin_10 | DFO DifferentialEvolution | 17.37 | 4.172 | 29.45 |
| rastrigin_10 | DFO ParticleSwarm | 2.985 | 0.995 | 4.975 |
| rastrigin_10 | MATLAB fminsearch (unbounded) | 112.4 | 86.56 | 136.3 |
| rastrigin_10 | MATLAB patternsearch | 8.619e-09 | 5.546e-09 | 1.094e-08 |
| rastrigin_10 | MATLAB ga | 1.1e-05 | 7.889e-06 | 0.995 |
| rastrigin_10 | MATLAB particleswarm | 4.975 | 2.985 | 10.95 |
| ackley_10 | DFO NelderMead | 19.44 | 19.19 | 19.82 |
| ackley_10 | DFO PatternSearch | 2.234e-06 | 2.046e-06 | 2.428e-06 |
| ackley_10 | DFO DifferentialEvolution | 3.586e-08 | 1.678e-08 | 4.659e-08 |
| ackley_10 | DFO ParticleSwarm | **1.603e-13** | 4.441e-16 | 2.317 |
| ackley_10 | MATLAB fminsearch (unbounded) | 19.68 | 19.51 | 19.81 |
| ackley_10 | MATLAB patternsearch | 7.746e-05 | 5.948e-05 | 9.241e-05 |
| ackley_10 | MATLAB ga | 0.000625 | 0.0002161 | 0.001672 |
| ackley_10 | MATLAB particleswarm | 8.557e-09 | 1.649e-09 | 2.051e-08 |
| rosenbrock_10 | DFO NelderMead | **1.401e-08** | 3.544e-09 | 3.987 |
| rosenbrock_10 | DFO PatternSearch | 0.678 | 0.2645 | 4.692 |
| rosenbrock_10 | DFO DifferentialEvolution | 5.046 | 1.014e-09 | 5.157 |
| rosenbrock_10 | DFO ParticleSwarm | 4.584 | 0.001866 | 79.42 |
| rosenbrock_10 | MATLAB fminsearch (unbounded) | 9.003 | 2.284 | 88.59 |
| rosenbrock_10 | MATLAB patternsearch | 4.039 | 0.08018 | 92.26 |
| rosenbrock_10 | MATLAB ga | 2.886 | 0.1409 | 5.982 |
| rosenbrock_10 | MATLAB particleswarm | 4.442 | 3.999 | 7.667 |
| abs_sum_10 | DFO NelderMead | 0.8718 | 0.0001272 | 1.566 |
| abs_sum_10 | DFO PatternSearch | 8.076 | 1.823 | 11 |
| abs_sum_10 | DFO DifferentialEvolution | **4.461e-05** | 1.02e-05 | 0.002105 |
| abs_sum_10 | DFO ParticleSwarm | 1.062 | 0.5402 | 1.332 |
| abs_sum_10 | MATLAB fminsearch (unbounded) | 21.62 | 14.87 | 41.86 |
| abs_sum_10 | MATLAB patternsearch | 4.462 | 1.855 | 7.071 |
| abs_sum_10 | MATLAB ga | 1.173 | 0.6563 | 7.077 |
| abs_sum_10 | MATLAB particleswarm | 9 | 2.664 | 11 |
| sphere_30 | DFO NelderMead | 7.436 | 2.886 | 46.58 |
| sphere_30 | DFO PatternSearch | **4.872e-08** | 2.722e-08 | 5.219e-07 |
| sphere_30 | DFO DifferentialEvolution | 0.009693 | 0.007981 | 0.01487 |
| sphere_30 | DFO ParticleSwarm | 0.0002721 | 0.0001194 | 0.002066 |
| sphere_30 | MATLAB fminsearch (unbounded) | 13.32 | 5.947 | 28.49 |
| sphere_30 | MATLAB patternsearch | 1.281e-07 | 8.38e-08 | 1.278e-06 |
| sphere_30 | MATLAB ga | 0.2676 | 0.2063 | 0.5699 |
| sphere_30 | MATLAB particleswarm | 0.002815 | 0.0002121 | 0.005659 |

## Performance results

**Table 4. Performance: evaluations used and time per solve, medians of five repeats.**

| case | solver | median evaluations | median ms |
|---|---|---:|---:|
| rastrigin_2 | DFO NelderMead | 108 | 4.99 |
| rastrigin_2 | DFO PatternSearch | 1145 | 14.7 |
| rastrigin_2 | DFO DifferentialEvolution | 9100 | 246 |
| rastrigin_2 | DFO ParticleSwarm | 15251 | 395 |
| rastrigin_2 | MATLAB fminsearch (unbounded) | 58 | 12.8 |
| rastrigin_2 | MATLAB patternsearch | 211 | 55.5 |
| rastrigin_2 | MATLAB ga | 6945 | 112 |
| rastrigin_2 | MATLAB particleswarm | 20100 | 130 |
| rastrigin_10 | DFO NelderMead | 1310 | 105 |
| rastrigin_10 | DFO PatternSearch | 9017 | 213 |
| rastrigin_10 | DFO DifferentialEvolution | 20000 | 559 |
| rastrigin_10 | DFO ParticleSwarm | 20098 | 544 |
| rastrigin_10 | MATLAB fminsearch (unbounded) | 1113 | 6.9 |
| rastrigin_10 | MATLAB patternsearch | 3510 | 90.2 |
| rastrigin_10 | MATLAB ga | 19105 | 208 |
| rastrigin_10 | MATLAB particleswarm | 20100 | 119 |
| ackley_10 | DFO NelderMead | 1676 | 145 |
| ackley_10 | DFO PatternSearch | 8637 | 256 |
| ackley_10 | DFO DifferentialEvolution | 20000 | 671 |
| ackley_10 | DFO ParticleSwarm | 20098 | 639 |
| ackley_10 | MATLAB fminsearch (unbounded) | 900 | 7.21 |
| ackley_10 | MATLAB patternsearch | 3173 | 82.1 |
| ackley_10 | MATLAB ga | 19105 | 239 |
| ackley_10 | MATLAB particleswarm | 20100 | 135 |
| rosenbrock_10 | DFO NelderMead | 8834 | 755 |
| rosenbrock_10 | DFO PatternSearch | 20000 | 1.92e+03 |
| rosenbrock_10 | DFO DifferentialEvolution | 20000 | 619 |
| rosenbrock_10 | DFO ParticleSwarm | 20098 | 585 |
| rosenbrock_10 | MATLAB fminsearch (unbounded) | 3015 | 15.9 |
| rosenbrock_10 | MATLAB patternsearch | 20000 | 492 |
| rosenbrock_10 | MATLAB ga | 19105 | 211 |
| rosenbrock_10 | MATLAB particleswarm | 20100 | 125 |
| abs_sum_10 | DFO NelderMead | 13419 | 1.03e+03 |
| abs_sum_10 | DFO PatternSearch | 19669 | 1.03e+03 |
| abs_sum_10 | DFO DifferentialEvolution | 20000 | 535 |
| abs_sum_10 | DFO ParticleSwarm | 20098 | 506 |
| abs_sum_10 | MATLAB fminsearch (unbounded) | 1845 | 9.08 |
| abs_sum_10 | MATLAB patternsearch | 2129 | 50.1 |
| abs_sum_10 | MATLAB ga | 19105 | 203 |
| abs_sum_10 | MATLAB particleswarm | 20100 | 126 |
| sphere_30 | DFO NelderMead | 20000 | 3.69e+03 |
| sphere_30 | DFO PatternSearch | 20000 | 4.43e+03 |
| sphere_30 | DFO DifferentialEvolution | 20000 | 450 |
| sphere_30 | DFO ParticleSwarm | 20099 | 410 |
| sphere_30 | MATLAB fminsearch (unbounded) | 20000 | 129 |
| sphere_30 | MATLAB patternsearch | 20000 | 321 |
| sphere_30 | MATLAB ga | 19210 | 320 |
| sphere_30 | MATLAB particleswarm | 20200 | 174 |

## What the numbers say

Medians over five repeats, 20000 evaluations (Table 3 for objectives, Table 4 for cost).

- **Differential evolution** (`DFO` against `ga`, the nearest MATLAB method). With its former default (every mutant built around a random member) `DFO` differential evolution was far from the minimum at this budget: median 69 on `rastrigin_10`, 8.5 on `ackley_10`, 1117 on `rosenbrock_10`, 9 on `abs_sum_10` and 138 on `sphere_30`. The default now builds half of the mutants around the best member (`best_mix` 0.5). Against `ga` it is ahead on `ackley_10` (3.6e-8 against 6.3e-4), `abs_sum_10` (4.5e-5 against 1.2) and `sphere_30` (9.7e-3 against 0.27), and behind on `rastrigin_10` (17 against 1.1e-5) and `rosenbrock_10` (5.0 against 2.9). A separate sweep of `crossover_rate` on `rastrigin_10` (a separable function) gave 7e-4 at 0.1 against 17 at 0.9, at the price of 7.5e-3 against 4e-7 on `sphere_30`; one default cannot serve both, so `crossover_rate` is the setting to lower for separable problems.
- **Particle swarm** (`DFO` against `particleswarm`). Ahead on `rastrigin_10` (2.99 against 4.98), `ackley_10` (1.6e-13 against 8.6e-9), `abs_sum_10` (1.06 against 9) and `sphere_30` (2.7e-4 against 2.8e-3); level on `rosenbrock_10` (4.58 against 4.44) and `rastrigin_2` (both reach 0).
- **Pattern search** (`DFO` against `patternsearch`). When an evaluation budget is given and a run converges with budget left, `DFO` now restarts from the best point with other mesh sizes and polling bases (coordinate axes on an unscaled mesh, and random orthonormal directions). Result: ahead on both Rastrigin cases (7.9e-11 and 5.5e-10 against 1.4e-9 and 8.6e-9), on `ackley_10` (2.2e-6 against 7.7e-5), `sphere_30` (4.9e-8 against 1.3e-7) and `rosenbrock_10` (0.68 against 4.0); behind on `abs_sum_10` (8.1 against 4.5), which is the one open pattern-search case.
- **Nelder-Mead** (`DFO` against `fminsearch`). Bounds are now enforced by folding a point back into the box rather than clamping it, and a converged simplex is restarted from the best point while restarts keep improving. `DFO` is now far ahead on `rosenbrock_10` (1.4e-8 against 9.0; before the change a simplex pinned against a face of the box ended at 2.5e4) and on `abs_sum_10` (0.87 against 21.6), ahead on `rastrigin_10` (78 against 112) and `sphere_30` (7.4 against 13.3), level on `ackley_10` (19.4 against 19.7) and behind on `rastrigin_2` (24.9 against 16.9): a simplex is a local method and both stop in a local minimum there.
- **Best solver per case** (bold in Table 3) is listed there; no single solver wins everywhere, which is the reason to keep the family.

## Not done

- The mesh adaptive direct search solvers of `DFO` (`OrthoMads`, `LtMads`, `MadsAdvanced`) have no MATLAB counterpart in these toolboxes and are not in the table.
- The starting points of the two sides differ (each draws from its own stream); a shared list of starts would tighten the comparison for the local methods.
- Constrained problems and noisy objectives were not run here.
- Open weak spots: `DFO` pattern search on `abs_sum_10`, `DFO` differential evolution against `ga` on `rastrigin_10` and `rosenbrock_10` with its default crossover rate, and `DFO` Nelder-Mead on `rastrigin_2`.
