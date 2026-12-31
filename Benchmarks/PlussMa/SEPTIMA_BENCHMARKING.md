# Septima against Minimax and MATLAB

> Note: the Linux timings in this report were taken before Linux has its own vector paths for elementwise Series operations, so they reflect the plain-loop fallback and will be remeasured after that work lands.

Septima is the functional optimizer of PlussMa for problems with many parameters: Adam or limited-memory BFGS on an objective written in `Series` arithmetic, with bounds, equality and inequality constraints. `Minimax` (PlussAI) is its object-style counterpart: the same Adam update and the same augmented-Lagrangian constraint idea, driven by a user loop. This report compares the two, and MATLAB `fminunc` / `fmincon` as the classical reference, on three kinds of problem: a long curved valley, a constrained least-squares problem, and an objective that is NaN outside part of the space. MATLAB has no counterpart to Septima's step recovery; the `fmincon` rows are there to show what a Hessian-based solver reaches on the same problem, and where it stops being practical (it needs a dense or limited-memory Hessian, which Septima never forms).

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| Source revision | `b719aa5f3` of `main` |
| Machine | One whole compute node of a research cluster, used exclusively by this run: two Intel Xeon Gold 5320 processors (52 cores, 2.2 GHz, 256 GB), Linux 4.18 on x86_64 |
| Build | `pluss` built from this tree, `-O3 -march=native`, gcc 13.2.0 (conda-forge), x86_64; OpenBLAS from dependency pack `deps-7`; CPU only, Float64 |
| MATLAB | R2023a Update 8 (9.14.0.2891782), `-batch`, default threads; Optimization Toolbox 9.5 |
| Load | None: the node was exclusive, so the times are those of an idle machine. |
| Platform difference | The random matrices and right-hand sides are drawn with `std::normal_distribution`, whose output differs between the C++ libraries of macOS and Linux, so the objectives of the constrained least-squares rows differ from the macOS run of 2026-12-21. Septima, Minimax and MATLAB read the same dumped numbers within a run. |
| First MATLAB call | The first `fminunc` and `fmincon` rows (`rosenbrock_10`: 1.4 s and 0.58 s) include MATLAB's start-up compilation; the same solvers take 67 ms and 466 ms on `rosenbrock_100`, which has ten times the variables. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH
export CXXFLAGS="-march=native"          # the build uses -O3; do not leave the conda -O2 flags in CXXFLAGS
P=<tool folder>/pluss; B="--project . --build-dir <build folder> --release"
$P run $B PlussMa/benchmarks/septima_vs_minimax_bench.cpp -- dump /tmp/optim_data
$P run $B PlussMa/benchmarks/septima_vs_minimax_bench.cpp -- run /tmp/optim_data > septima.txt
matlab -batch "addpath('PlussMa/benchmarks'); septima_vs_fmincon('/tmp/optim_data','fmincon.jsonl')"
```

Programs: [`septima_vs_minimax_bench.cpp`](../../PlussMa/benchmarks/septima_vs_minimax_bench.cpp), [`septima_vs_fmincon.m`](../../PlussMa/benchmarks/septima_vs_fmincon.m). Raw output: [`septima_vs_minimax_linux_x86_64_2026-12-29.txt`](../../PlussMa/benchmarks/septima_vs_minimax_linux_x86_64_2026-12-29.txt). The random matrices come from `std::mt19937_64` seeded with 20261223 (entries standard normal) and are written to disk by `dump`, so MATLAB reads the same numbers.

## Problems

**Table 1. The problems.**

| Problem | Definition | Start |
|---|---|---|
| `rosenbrock_n` | `sum_(i<n) (1 - x_i)^2 + 100 (x_(i+1) - x_i^2)^2`, minimum 0 at all ones. Curved, narrow valley, any n. | alternating -1.2, 1 |
| `simplex_ls_n` | `|A x - b|^2` with `A` of size 2n by n, `b` random, under `sum x = 1`, `x >= 0`. | uniform 1/n |
| `log_barrier_n` | `sum 0.5 x_i^2 - log x_i`, minimum at all ones, and NaN for `x_i <= 0`. Adam with step 3 from 2 lands at -1 on its first step. | all 2 |

## Settings

Septima and Minimax get the same budget (1000 iterations, 2000 for n = 1000) and the same Adam learning rate (0.01 on Rosenbrock and simplex, 3.0 on the barrier problem). Septima L-BFGS uses the strong-Wolfe line search with its defaults. Minimax constraint settings: dual learning rate 1.0, equality penalty 10. MATLAB gets an analytic gradient, `fmincon` interior-point uses the limited-memory Hessian approximation, `fminunc` uses quasi-Newton; limits 1000 iterations.

## How to read the tables

Every table is numbered and titled; the text refers to them by number. Accuracy (what each solver reached) and performance (what it cost) are in separate tables.

**Table 2. Columns and how their values are obtained.**

| Column | Meaning and how it is obtained |
|---|---|
| objective | The objective value at the returned point computed in plain double arithmetic outside the solver. Lower is better. |
| converged | The solver's own claim: Septima exit flag Converged (gradient, step and constraint violation all within tolerance), `fmincon` exit flag above 0. Minimax has no stopping rule, so it always runs the full count and reports `no`. |
| constraint violation | Largest of `|sum x - 1|` and the most negative `x` (0 where there are no constraints). |
| largest gradient component | The largest absolute component of the objective gradient at the returned point, from the autodiff tape (MATLAB: the supplied gradient). At a constrained optimum it is not zero; compare it with the other rows of the same case. |
| ms | Wall-clock milliseconds of one solve. |
| iterations, evaluations | Iterations run, and objective evaluations (an L-BFGS line search spends several per iteration; Adam spends one). |

## Accuracy results

**Table 3. Accuracy: objective, convergence flag, constraint violation and gradient at the returned point.**

| case | solver | objective | converged | constraint violation | largest gradient component |
|---|---|---:|---|---:|---:|
| rosenbrock_10 | septima L-BFGS | 0 | yes | 0 | 1.02e-09 |
| rosenbrock_10 | septima Adam | 9.361535 | no | 0 | 1.47 |
| rosenbrock_10 | Minimax Adam | 9.361535 | no | 0 | 1.47 |
| rosenbrock_10 | fminunc quasi-newton | 4.378797127e-10 | yes | 0 | 0.000628 |
| rosenbrock_10 | fmincon interior-point | 8.295766475e-16 | yes | 0 | 5.81e-07 |
| rosenbrock_100 | septima L-BFGS | 0 | yes | 0 | 3.99e-08 |
| rosenbrock_100 | septima Adam | 98.452251 | no | 0 | 1.47 |
| rosenbrock_100 | Minimax Adam | 98.452251 | no | 0 | 1.47 |
| rosenbrock_100 | fminunc quasi-newton | 1.523492573e-09 | yes | 0 | 0.000552 |
| rosenbrock_100 | fmincon interior-point | 4.062968647e-15 | yes | 0 | 5.73e-07 |
| rosenbrock_1000 | septima L-BFGS | 587.315379 | no | 0 | 5.51 |
| rosenbrock_1000 | septima Adam | 987.514353 | no | 0 | 2.4 |
| rosenbrock_1000 | Minimax Adam | 987.514353 | no | 0 | 2.4 |
| rosenbrock_1000 | fminunc quasi-newton | 785.2986294 | no | 0 | 4.02 |
| rosenbrock_1000 | fmincon interior-point | 790.1941377 | no | 0 | 6.07 |
| simplex_ls_50 | septima L-BFGS | 71.927836 | yes | 1.55e-07 | 47.2 |
| simplex_ls_50 | septima Adam | 71.927827 | no | 1.23e-06 | 47.2 |
| simplex_ls_50 | Minimax Adam | 71.927838 | no | 1.11e-16 | 47.2 |
| simplex_ls_50 | fmincon interior-point | 71.92785088 | yes | 0 | 47.2 |
| simplex_ls_50 | fmincon sqp | 71.92783768 | yes | 0 | 47.2 |
| simplex_ls_200 | septima L-BFGS | 386.133764 | yes | 4.87e-07 | 102 |
| simplex_ls_200 | septima Adam | 386.116072 | no | 0.000466 | 102 |
| simplex_ls_200 | Minimax Adam | 386.133783 | no | 9.33e-15 | 102 |
| simplex_ls_200 | fmincon interior-point | 386.133796 | yes | 0 | 102 |
| simplex_ls_200 | fmincon sqp | 386.133783 | yes | 0 | 102 |
| simplex_ls_500 | septima L-BFGS | 899.79301 | yes | 1.81e-08 | 176 |
| simplex_ls_500 | septima Adam | 899.355447 | no | 0.00673 | 176 |
| simplex_ls_500 | Minimax Adam | 899.793011 | no | 3.05e-10 | 176 |
| simplex_ls_500 | fmincon interior-point | 899.7930183 | yes | 0 | 176 |
| simplex_ls_500 | fmincon sqp | 899.7930112 | yes | 0 | 176 |
| log_barrier_100 | septima L-BFGS | 50 | yes | 0 | 1.36e-12 |
| log_barrier_100 | septima Adam | 50 | yes | 0 | 2.54e-09 |
| log_barrier_100 | Minimax Adam | 50 | no | 0 | 4.44e-16 |
| log_barrier_1000 | septima L-BFGS | 500 | yes | 0 | 1.36e-12 |
| log_barrier_1000 | septima Adam | 500 | yes | 0 | 2.54e-09 |
| log_barrier_1000 | Minimax Adam | 500 | no | 0 | 0 |
| sqrt_fit_100 | septima L-BFGS | 0 | yes | 0 | 1.2e-11 |
| sqrt_fit_100 | septima Adam | 0 | yes | 0 | 1.9e-10 |
| sqrt_fit_100 | Minimax Adam | 0 | no | 0 | 3.33e-16 |
| sqrt_fit_1000 | septima L-BFGS | 0 | yes | 0 | 1.2e-11 |
| sqrt_fit_1000 | septima Adam | 0 | yes | 0 | 1.9e-10 |
| sqrt_fit_1000 | Minimax Adam | 1.085785 | no | 0 | 0.0319 |

## Performance results

**Table 4. Performance: time, iterations and evaluations of the runs of Table 3.**

| case | solver | ms | iterations | evaluations |
|---|---|---:|---:|---:|
| rosenbrock_10 | septima L-BFGS | 47.46 | 74 | 245 |
| rosenbrock_10 | septima Adam | 100.2 | 1000 | 1000 |
| rosenbrock_10 | Minimax Adam | 88.97 | 1000 | 1000 |
| rosenbrock_10 | fminunc quasi-newton | 1363 | 76 | 85 |
| rosenbrock_10 | fmincon interior-point | 579.1 | 73 | 87 |
| rosenbrock_100 | septima L-BFGS | 278.7 | 528 | 1680 |
| rosenbrock_100 | septima Adam | 107.6 | 1000 | 1000 |
| rosenbrock_100 | Minimax Adam | 95.76 | 1000 | 1000 |
| rosenbrock_100 | fminunc quasi-newton | 67.29 | 504 | 565 |
| rosenbrock_100 | fmincon interior-point | 466.2 | 527 | 607 |
| rosenbrock_1000 | septima L-BFGS | 1476 | 2000 | 6355 |
| rosenbrock_1000 | septima Adam | 342.1 | 2000 | 2000 |
| rosenbrock_1000 | Minimax Adam | 282.1 | 2000 | 2000 |
| rosenbrock_1000 | fminunc quasi-newton | 2963 | 1001 | 1122 |
| rosenbrock_1000 | fmincon interior-point | 5036 | 1000 | 1127 |
| simplex_ls_50 | septima L-BFGS | 38.98 | 61 | 213 |
| simplex_ls_50 | septima Adam | 155.7 | 1000 | 1000 |
| simplex_ls_50 | Minimax Adam | 200.4 | 1000 | 1000 |
| simplex_ls_50 | fmincon interior-point | 134.3 | 18 | 19 |
| simplex_ls_50 | fmincon sqp | 109.4 | 37 | 199 |
| simplex_ls_200 | septima L-BFGS | 95.81 | 91 | 302 |
| simplex_ls_200 | septima Adam | 328.6 | 1000 | 1000 |
| simplex_ls_200 | Minimax Adam | 371.4 | 1000 | 1000 |
| simplex_ls_200 | fmincon interior-point | 105.2 | 17 | 18 |
| simplex_ls_200 | fmincon sqp | 594.3 | 77 | 515 |
| simplex_ls_500 | septima L-BFGS | 195.9 | 88 | 354 |
| simplex_ls_500 | septima Adam | 607.2 | 1000 | 1000 |
| simplex_ls_500 | Minimax Adam | 641.4 | 1000 | 1000 |
| simplex_ls_500 | fmincon interior-point | 168.3 | 22 | 23 |
| simplex_ls_500 | fmincon sqp | 3314 | 109 | 890 |
| log_barrier_100 | septima L-BFGS | 1.416 | 7 | 22 |
| log_barrier_100 | septima Adam | 29.23 | 383 | 383 |
| log_barrier_100 | Minimax Adam | 60.63 | 1000 | 1000 |
| log_barrier_1000 | septima L-BFGS | 2.123 | 7 | 22 |
| log_barrier_1000 | septima Adam | 47.08 | 383 | 383 |
| log_barrier_1000 | Minimax Adam | 181.1 | 2000 | 2000 |
| sqrt_fit_100 | septima L-BFGS | 1.483 | 8 | 25 |
| sqrt_fit_100 | septima Adam | 27.36 | 400 | 400 |
| sqrt_fit_100 | Minimax Adam | 53.49 | 1000 | 1000 |
| sqrt_fit_1000 | septima L-BFGS | 2.166 | 8 | 25 |
| sqrt_fit_1000 | septima Adam | 45.18 | 400 | 400 |
| sqrt_fit_1000 | Minimax Adam | 164 | 2000 | 2000 |

## What the numbers say

- **Septima Adam and Minimax Adam are the same update.** On the unconstrained problems they return the same objective to the printed digits (Table 3, for example `rosenbrock_100`: 98.452251 for both) and the same gradient to three digits, so the two are interchangeable there. Their times differ by at most 21% on the unconstrained problems (108 and 96 ms at n = 100, 342 and 282 ms at n = 1000).
- **Septima L-BFGS solves the curved valley** (Table 3 for the objective, Table 4 for the cost). It reaches 0 on `rosenbrock_10` and `rosenbrock_100` and reports converged, as `fminunc` and `fmincon` do; the iteration counts are alike (74 and 528 against 76 and 504 for `fminunc`). At n = 100 `fminunc` is 4.1 times faster (67 ms against 279 ms). At n = 1000 none of the Hessian-based solvers converge within the budget (`fminunc` and `fmincon` stop at 785 and 790 after 1000 iterations, Septima L-BFGS at 587 after 2000), and Adam is far behind (about 988).
- **Constrained least squares** (Tables 3 and 4). `fmincon` interior-point reaches 71.92785 (n = 50), 386.1338 (n = 200) and 899.7930 (n = 500). Septima L-BFGS reaches 71.927836, 386.133764 and 899.79301 in 61, 91 and 88 iterations, converged, with a constraint violation under 5e-7; the `fmincon` sqp objectives agree to 7 digits. Septima Adam ends 3e-7 to 5e-4 away in 1000 iterations, not converged, with violations of 1e-6 to 7e-3, and Minimax Adam matches to 6 digits with violations of 1e-16 to 3e-10. In time Septima L-BFGS takes 39 ms, 96 ms and 196 ms against `fmincon` interior-point 134 ms, 105 ms and 168 ms: it is 3.4 times faster at n = 50 and 1.2 times slower at n = 500; `fmincon` sqp needs 3.3 s at n = 500. Before the bound-handling change Septima L-BFGS did not converge on these problems (on the macOS data it stopped at 71.9 against 63.2 at n = 50 after 51 thousand evaluations): bounds were handled by clipping after an unrestricted quasi-Newton step. Variables held at an active bound are now left out of the quasi-Newton model and the search direction.
- **A step into an undefined region** (Table 3, `log_barrier_n` and `sqrt_fit_n`). On `log_barrier_n` (the value is NaN for x <= 0, but the gradient there is finite and zero at x = -1) Minimax's `step` sees only gradients, and a finite zero gradient looks like a stationary point, so the optimizer cannot know the loss is undefined there; `Minimax::report_objective(loss)`, called before `step`, tells it the loss value, and with it Minimax undoes the step and shortens it exactly as for a non-finite gradient. The benchmark calls it, and Minimax Adam reaches the minimum on both sizes (50 and 500). On `sqrt_fit_n` (value and gradient NaN for x < 0) Minimax now undoes the step and shortens it (`nan_recovery_attempts`, default 8): it reaches 0 at n = 100 and 1.09 at n = 1000 after 2000 iterations, still converging because each recovery permanently scales its steps by 0.5. Septima Adam used to stop at the first non-finite value; it now undoes the step, halves the step scale and continues (`nonfinite_retries`, default 8), reaching the minimum on both problems (383 and 400 iterations, gradient under 3e-9). Septima L-BFGS never left the domain: its line search shortens the step. Each change has a regression test.

## Not done

- Torch's optimizers and the MATLAB deep-learning optimizers were not run.
- Without `report_objective` Minimax cannot see an objective that is NaN while its gradient is finite, because `step` receives gradients only; Septima evaluates the objective itself, which is why it recovers there without being told. Minimax's Adam, AdamW, SGD and RMSprop primal methods were not each benchmarked; Septima's two optimizers (Adam and L-BFGS) were.
- MATLAB ran 1000 iterations on `rosenbrock_1000` and Septima 2000; a run with equal budgets would remove that difference.
- Constrained problems with equalities and inequalities of other shapes than the simplex were not run.
