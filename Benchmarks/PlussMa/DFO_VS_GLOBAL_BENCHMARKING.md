# DFO against the MATLAB global and derivative-free solvers

The derivative-free solvers of PlussMa (`DFO`: Nelder-Mead, pattern search, differential evolution, particle swarm) against MATLAB's `fminsearch`, `patternsearch`, `ga` and `particleswarm`, on six bounded test functions with a fixed budget of 20000 function evaluations and five repeats. Septima and Optima are gradient methods and are compared elsewhere ([Septima](SEPTIMA_BENCHMARKING.md), [Optima](OPTIMA_VS_FMINCON_BENCHMARKING.md)).

## Environment

Apple M1 Pro, macOS 27.2.1, `pluss` build (RelWithDebInfo, CPU, Float64), MATLAB R2025b Update 4 with the Global Optimization Toolbox, 2026-12-21. Other sessions shared the machine, so only large time ratios mean anything.

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH
P=<tool folder>/pluss; B="--project . --build-dir <build folder>"
$P run $B PlussMa/benchmarks/dfo_vs_global_bench.cpp -- run > dfo.txt
matlab -batch "addpath('PlussMa/benchmarks'); dfo_vs_global('dfo_matlab.jsonl')"
```

Programs: [`dfo_vs_global_bench.cpp`](../../PlussMa/benchmarks/dfo_vs_global_bench.cpp), [`dfo_vs_global.m`](../../PlussMa/benchmarks/dfo_vs_global.m). Raw output (one JSON line per solver, case and repeat): [`dfo_vs_global_darwin_arm64_2026-12-21.txt`](../../PlussMa/benchmarks/dfo_vs_global_darwin_arm64_2026-12-21.txt).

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
| rastrigin_2 | DFO PatternSearch | 7.561e-11 | 1.688e-11 | 1.968e-10 |
| rastrigin_2 | DFO DifferentialEvolution | **1.776e-15** | 0 | 1.776e-15 |
| rastrigin_2 | DFO ParticleSwarm | **1.776e-15** | 0 | 1.776e-15 |
| rastrigin_2 | MATLAB fminsearch (unbounded) | 16.91 | 9.95 | 33.83 |
| rastrigin_2 | MATLAB patternsearch | 1.428e-09 | 2.221e-10 | 1.978e-09 |
| rastrigin_2 | MATLAB ga | 1.131e-08 | 4.302e-10 | 2.863e-08 |
| rastrigin_2 | MATLAB particleswarm | **0** | 0 | 0 |
| rastrigin_10 | DFO NelderMead | 77.61 | 71.64 | 136.3 |
| rastrigin_10 | DFO PatternSearch | **4.764e-10** | 3.208e-10 | 5.719e-10 |
| rastrigin_10 | DFO DifferentialEvolution | 17.37 | 4.172 | 29.45 |
| rastrigin_10 | DFO ParticleSwarm | 2.985 | 0.995 | 4.975 |
| rastrigin_10 | MATLAB fminsearch (unbounded) | 112.4 | 86.56 | 136.3 |
| rastrigin_10 | MATLAB patternsearch | 8.619e-09 | 5.546e-09 | 1.094e-08 |
| rastrigin_10 | MATLAB ga | 1.1e-05 | 7.889e-06 | 0.995 |
| rastrigin_10 | MATLAB particleswarm | 4.975 | 2.985 | 10.95 |
| ackley_10 | DFO NelderMead | 19.44 | 19.19 | 19.82 |
| ackley_10 | DFO PatternSearch | 2.521e-06 | 1.42e-06 | 2.927e-06 |
| ackley_10 | DFO DifferentialEvolution | 3.586e-08 | 1.678e-08 | 4.659e-08 |
| ackley_10 | DFO ParticleSwarm | **1.035e-13** | 7.55e-15 | 2.317 |
| ackley_10 | MATLAB fminsearch (unbounded) | 19.68 | 19.51 | 19.81 |
| ackley_10 | MATLAB patternsearch | 7.746e-05 | 5.948e-05 | 9.241e-05 |
| ackley_10 | MATLAB ga | 0.000625 | 0.0002161 | 0.001672 |
| ackley_10 | MATLAB particleswarm | 8.557e-09 | 1.649e-09 | 2.051e-08 |
| rosenbrock_10 | DFO NelderMead | **1.401e-08** | 3.544e-09 | 3.987 |
| rosenbrock_10 | DFO PatternSearch | 4.565 | 0.4039 | 92.01 |
| rosenbrock_10 | DFO DifferentialEvolution | 5.046 | 1.014e-09 | 5.157 |
| rosenbrock_10 | DFO ParticleSwarm | 4.584 | 0.001866 | 79.42 |
| rosenbrock_10 | MATLAB fminsearch (unbounded) | 9.003 | 2.284 | 88.59 |
| rosenbrock_10 | MATLAB patternsearch | 4.039 | 0.08018 | 92.26 |
| rosenbrock_10 | MATLAB ga | 2.886 | 0.1409 | 5.982 |
| rosenbrock_10 | MATLAB particleswarm | 4.442 | 3.999 | 7.667 |
| abs_sum_10 | DFO NelderMead | 0.02513 | 0.0001272 | 1.566 |
| abs_sum_10 | DFO PatternSearch | 7.334 | 4.581 | 11 |
| abs_sum_10 | DFO DifferentialEvolution | **4.461e-05** | 1.02e-05 | 0.002105 |
| abs_sum_10 | DFO ParticleSwarm | 1.062 | 0.5402 | 1.332 |
| abs_sum_10 | MATLAB fminsearch (unbounded) | 21.62 | 14.87 | 41.86 |
| abs_sum_10 | MATLAB patternsearch | 4.462 | 1.855 | 7.071 |
| abs_sum_10 | MATLAB ga | 1.173 | 0.6563 | 7.077 |
| abs_sum_10 | MATLAB particleswarm | 9 | 2.664 | 11 |
| sphere_30 | DFO NelderMead | 7.436 | 2.886 | 46.58 |
| sphere_30 | DFO PatternSearch | **8.003e-08** | 3.733e-09 | 3.921e-07 |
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
| rastrigin_2 | DFO NelderMead | 108 | 5.34 |
| rastrigin_2 | DFO PatternSearch | 1098 | 12.7 |
| rastrigin_2 | DFO DifferentialEvolution | 9100 | 285 |
| rastrigin_2 | DFO ParticleSwarm | 15251 | 439 |
| rastrigin_2 | MATLAB fminsearch (unbounded) | 58 | 5.83 |
| rastrigin_2 | MATLAB patternsearch | 211 | 33.7 |
| rastrigin_2 | MATLAB ga | 6945 | 58.3 |
| rastrigin_2 | MATLAB particleswarm | 20100 | 62.1 |
| rastrigin_10 | DFO NelderMead | 1310 | 108 |
| rastrigin_10 | DFO PatternSearch | 9131 | 166 |
| rastrigin_10 | DFO DifferentialEvolution | 20000 | 637 |
| rastrigin_10 | DFO ParticleSwarm | 20098 | 585 |
| rastrigin_10 | MATLAB fminsearch (unbounded) | 1113 | 7.85 |
| rastrigin_10 | MATLAB patternsearch | 3510 | 49.8 |
| rastrigin_10 | MATLAB ga | 19105 | 131 |
| rastrigin_10 | MATLAB particleswarm | 20100 | 63.9 |
| ackley_10 | DFO NelderMead | 1676 | 149 |
| ackley_10 | DFO PatternSearch | 8328 | 207 |
| ackley_10 | DFO DifferentialEvolution | 20000 | 791 |
| ackley_10 | DFO ParticleSwarm | 20098 | 720 |
| ackley_10 | MATLAB fminsearch (unbounded) | 900 | 9.34 |
| ackley_10 | MATLAB patternsearch | 3173 | 47.3 |
| ackley_10 | MATLAB ga | 19105 | 133 |
| ackley_10 | MATLAB particleswarm | 20100 | 62.9 |
| rosenbrock_10 | DFO NelderMead | 8834 | 809 |
| rosenbrock_10 | DFO PatternSearch | 20000 | 1.08e+03 |
| rosenbrock_10 | DFO DifferentialEvolution | 20000 | 711 |
| rosenbrock_10 | DFO ParticleSwarm | 20098 | 657 |
| rosenbrock_10 | MATLAB fminsearch (unbounded) | 3015 | 11.7 |
| rosenbrock_10 | MATLAB patternsearch | 20000 | 239 |
| rosenbrock_10 | MATLAB ga | 19105 | 129 |
| rosenbrock_10 | MATLAB particleswarm | 20100 | 64.9 |
| abs_sum_10 | DFO NelderMead | 13419 | 1.07e+03 |
| abs_sum_10 | DFO PatternSearch | 20000 | 666 |
| abs_sum_10 | DFO DifferentialEvolution | 20000 | 609 |
| abs_sum_10 | DFO ParticleSwarm | 20098 | 553 |
| abs_sum_10 | MATLAB fminsearch (unbounded) | 1845 | 5.41 |
| abs_sum_10 | MATLAB patternsearch | 2129 | 30.6 |
| abs_sum_10 | MATLAB ga | 19105 | 120 |
| abs_sum_10 | MATLAB particleswarm | 20100 | 59.7 |
| sphere_30 | DFO NelderMead | 20000 | 3.68e+03 |
| sphere_30 | DFO PatternSearch | 20000 | 2.9e+03 |
| sphere_30 | DFO DifferentialEvolution | 20000 | 454 |
| sphere_30 | DFO ParticleSwarm | 20099 | 433 |
| sphere_30 | MATLAB fminsearch (unbounded) | 20000 | 61.1 |
| sphere_30 | MATLAB patternsearch | 20000 | 143 |
| sphere_30 | MATLAB ga | 19210 | 155 |
| sphere_30 | MATLAB particleswarm | 20200 | 84 |

## What the numbers say

Medians over five repeats, 20000 evaluations (Table 3 for objectives, Table 4 for cost).

- **Differential evolution** (`DFO` against `ga`, the nearest MATLAB method). With its former default (every mutant built around a random member) `DFO` differential evolution was far from the minimum at this budget: median 69 on `rastrigin_10`, 8.5 on `ackley_10`, 1117 on `rosenbrock_10`, 9 on `abs_sum_10` and 138 on `sphere_30`. The default now builds half of the mutants around the best member (`best_mix` 0.5). Against `ga` it is ahead on `ackley_10` (3.6e-8 against 6.3e-4), `abs_sum_10` (4.5e-5 against 1.2) and `sphere_30` (9.7e-3 against 0.27), and behind on `rastrigin_10` (17 against 1.1e-5) and `rosenbrock_10` (5.0 against 2.9). A separate sweep of `crossover_rate` on `rastrigin_10` (a separable function) gave 7e-4 at 0.1 against 17 at 0.9, at the price of 7.5e-3 against 4e-7 on `sphere_30`; one default cannot serve both, so `crossover_rate` is the setting to lower for separable problems.
- **Particle swarm** (`DFO` against `particleswarm`). Ahead on `rastrigin_10` (2.99 against 4.98), `ackley_10` (1e-13 against 8.6e-9), `abs_sum_10` (1.06 against 9) and `sphere_30` (2.7e-4 against 2.8e-3); level on `rosenbrock_10` (4.58 against 4.44) and `rastrigin_2` (both reach 0).
- **Pattern search** (`DFO` against `patternsearch`). When an evaluation budget is given and a run converges with budget left, `DFO` now restarts from the best point with other mesh sizes and polling bases (coordinate axes on an unscaled mesh, and random orthonormal directions). Result: ahead on both Rastrigin cases (7.6e-11 and 4.8e-10 against 1.4e-9 and 8.6e-9), on `ackley_10` (2.5e-6 against 7.7e-5) and `sphere_30` (8.0e-8 against 1.3e-7); level on `rosenbrock_10` (4.6 against 4.0); behind on `abs_sum_10` (7.3 against 4.5), which is the one open pattern-search case.
- **Nelder-Mead** (`DFO` against `fminsearch`). Bounds are now enforced by folding a point back into the box rather than clamping it, and a converged simplex is restarted from the best point while restarts keep improving. `DFO` is now far ahead on `rosenbrock_10` (1.4e-8 against 9.0; before the change a simplex pinned against a face of the box ended at 2.5e4) and on `abs_sum_10` (0.025 against 21.6), ahead on `rastrigin_10` (78 against 112) and `sphere_30` (7.4 against 13.3), level on `ackley_10` (19.4 against 19.7) and behind on `rastrigin_2` (24.9 against 16.9): a simplex is a local method and both stop in a local minimum there.
- **Best solver per case** (bold in Table 3) is listed there; no single solver wins everywhere, which is the reason to keep the family.

## Not done

- The mesh adaptive direct search solvers of `DFO` (`OrthoMads`, `LtMads`, `MadsAdvanced`) have no MATLAB counterpart in these toolboxes and are not in the table.
- The starting points of the two sides differ (each draws from its own stream); a shared list of starts would tighten the comparison for the local methods.
- Constrained problems and noisy objectives were not run here.
- Open weak spots: `DFO` pattern search on `abs_sum_10`, `DFO` differential evolution against `ga` on `rastrigin_10` and `rosenbrock_10` with its default crossover rate, and `DFO` Nelder-Mead on `rastrigin_2`.
