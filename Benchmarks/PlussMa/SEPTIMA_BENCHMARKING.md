# Septima against Minimax and MATLAB

Septima is the functional optimizer of PlussMa for problems with many parameters: Adam or limited-memory BFGS on an objective written in `Series` arithmetic, with bounds, equality and inequality constraints. `Minimax` (PlussAI) is its object-style counterpart: the same Adam update and the same augmented-Lagrangian constraint idea, driven by a user loop. This report compares the two, and MATLAB `fminunc` / `fmincon` as the classical reference, on three kinds of problem: a long curved valley, a constrained least-squares problem, and an objective that is NaN outside part of the space. MATLAB has no counterpart to Septima's step recovery; the `fmincon` rows are there to show what a Hessian-based solver reaches on the same problem, and where it stops being practical (it needs a dense or limited-memory Hessian, which Septima never forms).

## Environment

Apple M1 Pro, macOS 27.2.1, `pluss` build (RelWithDebInfo, CPU, Float64), MATLAB R2025b Update 4, Optimization Toolbox. Other sessions shared the machine, so ratios under about 3 are ties. Date 2026-12-21.

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH
P=<tool folder>/pluss; B="--project . --build-dir <build folder>"
$P run $B PlussMa/benchmarks/septima_vs_minimax_bench.cpp -- dump /tmp/optim_data
$P run $B PlussMa/benchmarks/septima_vs_minimax_bench.cpp -- run /tmp/optim_data > septima.txt
matlab -batch "addpath('PlussMa/benchmarks'); septima_vs_fmincon('/tmp/optim_data','fmincon.jsonl')"
```

Programs: [`septima_vs_minimax_bench.cpp`](../../PlussMa/benchmarks/septima_vs_minimax_bench.cpp), [`septima_vs_fmincon.m`](../../PlussMa/benchmarks/septima_vs_fmincon.m). Raw output: [`septima_vs_minimax_darwin_arm64_2026-12-21.txt`](../../PlussMa/benchmarks/septima_vs_minimax_darwin_arm64_2026-12-21.txt). The random matrices come from `std::mt19937_64` seeded with 20261223 (entries standard normal) and are written to disk by `dump`, so MATLAB reads the same numbers.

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
| rosenbrock_10 | fmincon interior-point | 9.611575398e-16 | yes | 0 | 6.25e-07 |
| rosenbrock_100 | septima L-BFGS | 0 | yes | 0 | 2.69e-08 |
| rosenbrock_100 | septima Adam | 98.452251 | no | 0 | 1.47 |
| rosenbrock_100 | Minimax Adam | 98.452251 | no | 0 | 1.47 |
| rosenbrock_100 | fminunc quasi-newton | 4.867263261e-11 | yes | 0 | 0.000135 |
| rosenbrock_100 | fmincon interior-point | 3.927165303e-14 | yes | 0 | 9.27e-07 |
| rosenbrock_1000 | septima L-BFGS | 586.672868 | no | 0 | 7.29 |
| rosenbrock_1000 | septima Adam | 987.514353 | no | 0 | 2.4 |
| rosenbrock_1000 | Minimax Adam | 987.514353 | no | 0 | 2.4 |
| rosenbrock_1000 | fminunc quasi-newton | 784.9722819 | no | 0 | 4.42 |
| rosenbrock_1000 | fmincon interior-point | 790.9233246 | no | 0 | 8.46 |
| simplex_ls_50 | septima L-BFGS | 63.219319 | yes | 2.8e-07 | 26.3 |
| simplex_ls_50 | septima Adam | 63.218771 | no | 4.2e-05 | 26.3 |
| simplex_ls_50 | Minimax Adam | 63.219322 | no | 8.9e-16 | 26.3 |
| simplex_ls_50 | fmincon interior-point | 63.21932567 | yes | 0 | 26.3 |
| simplex_ls_50 | fmincon sqp | 63.21932247 | yes | 6e-15 | 26.3 |
| simplex_ls_200 | septima L-BFGS | 384.90774 | yes | 5.9e-07 | 101 |
| simplex_ls_200 | septima Adam | 384.886606 | no | 0.00059 | 101 |
| simplex_ls_200 | Minimax Adam | 384.907761 | no | 2e-14 | 101 |
| simplex_ls_200 | fmincon interior-point | 384.907827 | yes | 2.2e-16 | 101 |
| simplex_ls_200 | fmincon sqp | 384.9077614 | yes | 9.5e-15 | 101 |
| simplex_ls_500 | septima L-BFGS | 897.296477 | yes | 5.7e-07 | 161 |
| simplex_ls_500 | septima Adam | 896.951211 | no | 0.0049 | 161 |
| simplex_ls_500 | Minimax Adam | 897.296517 | no | 5.2e-11 | 161 |
| simplex_ls_500 | fmincon interior-point | 897.2972176 | yes | 2.2e-16 | 161 |
| simplex_ls_500 | fmincon sqp | 897.2965169 | yes | 6.3e-14 | 161 |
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
| rosenbrock_10 | septima L-BFGS | 54.81 | 74 | 245 |
| rosenbrock_10 | septima Adam | 107.1 | 1000 | 1000 |
| rosenbrock_10 | Minimax Adam | 92.81 | 1000 | 1000 |
| rosenbrock_10 | fminunc quasi-newton | 3161 | 76 | 85 |
| rosenbrock_10 | fmincon interior-point | 936.5 | 73 | 87 |
| rosenbrock_100 | septima L-BFGS | 394.6 | 526 | 1669 |
| rosenbrock_100 | septima Adam | 111.7 | 1000 | 1000 |
| rosenbrock_100 | Minimax Adam | 96.58 | 1000 | 1000 |
| rosenbrock_100 | fminunc quasi-newton | 177.9 | 505 | 569 |
| rosenbrock_100 | fmincon interior-point | 468.5 | 533 | 592 |
| rosenbrock_1000 | septima L-BFGS | 1868 | 2000 | 6385 |
| rosenbrock_1000 | septima Adam | 297.2 | 2000 | 2000 |
| rosenbrock_1000 | Minimax Adam | 235.9 | 2000 | 2000 |
| rosenbrock_1000 | fminunc quasi-newton | 1785 | 1000 | 1139 |
| rosenbrock_1000 | fmincon interior-point | 1268 | 1000 | 1138 |
| simplex_ls_50 | septima L-BFGS | 45.88 | 62 | 232 |
| simplex_ls_50 | septima Adam | 150.7 | 1000 | 1000 |
| simplex_ls_50 | Minimax Adam | 198.4 | 1000 | 1000 |
| simplex_ls_50 | fmincon interior-point | 88.03 | 20 | 21 |
| simplex_ls_50 | fmincon sqp | 199.5 | 25 | 110 |
| simplex_ls_200 | septima L-BFGS | 81.3 | 83 | 266 |
| simplex_ls_200 | septima Adam | 240.7 | 1000 | 1000 |
| simplex_ls_200 | Minimax Adam | 277.8 | 1000 | 1000 |
| simplex_ls_200 | fmincon interior-point | 65 | 18 | 19 |
| simplex_ls_200 | fmincon sqp | 636.8 | 72 | 495 |
| simplex_ls_500 | septima L-BFGS | 201.3 | 101 | 313 |
| simplex_ls_500 | septima Adam | 618.3 | 1000 | 1000 |
| simplex_ls_500 | Minimax Adam | 661.8 | 1000 | 1000 |
| simplex_ls_500 | fmincon interior-point | 91 | 22 | 23 |
| simplex_ls_500 | fmincon sqp | 7566 | 122 | 963 |
| log_barrier_100 | septima L-BFGS | 1.588 | 7 | 22 |
| log_barrier_100 | septima Adam | 29.4 | 383 | 383 |
| log_barrier_100 | Minimax Adam | 200.5 | 1000 | 1000 |
| log_barrier_1000 | septima L-BFGS | 1.818 | 7 | 22 |
| log_barrier_1000 | septima Adam | 37.67 | 383 | 383 |
| log_barrier_1000 | Minimax Adam | 431.1 | 2000 | 2000 |
| sqrt_fit_100 | septima L-BFGS | 1.617 | 8 | 25 |
| sqrt_fit_100 | septima Adam | 26.49 | 400 | 400 |
| sqrt_fit_100 | Minimax Adam | 53.13 | 1000 | 1000 |
| sqrt_fit_1000 | septima L-BFGS | 2.236 | 8 | 25 |
| sqrt_fit_1000 | septima Adam | 38.32 | 400 | 400 |
| sqrt_fit_1000 | Minimax Adam | 133.2 | 2000 | 2000 |

## What the numbers say

- **Septima Adam and Minimax Adam are the same update.** On the unconstrained problems they return the same objective to the printed digits (Table 3, for example `rosenbrock_100`: 98.452251 for both) and the same gradient to three digits, so the two are interchangeable there. Their times are within the load noise of this machine.
- **Septima L-BFGS solves the curved valley** (Table 3 for the objective, Table 4 for the cost). It reaches 0 on `rosenbrock_10` and `rosenbrock_100` and reports converged, as `fminunc` and `fmincon` do; the iteration counts are alike (74 and 526 against 76 and 505 for `fminunc`). At n = 1000 none of the Hessian-based solvers converge within the budget (`fminunc` and `fmincon` stop at 785 and 791 after 1000 iterations, Septima L-BFGS at 587 after 2000), and Adam is far behind (about 988).
- **Constrained least squares** (Tables 3 and 4). `fmincon` interior-point reaches 63.2193 (n = 50), 384.9078 (n = 200) and 897.2972 (n = 500). Septima L-BFGS now reaches 63.219319, 384.90774 and 897.296477 in 62, 83 and 101 iterations, converged, with a constraint violation under 6e-7; the `fmincon` sqp objectives agree to 7 digits. Septima Adam stays 5e-5 to 4e-4 above in 1000 iterations with violations of 4e-5 to 5e-3, and Minimax Adam matches to 6 digits with violations near 1e-14. Before this change Septima L-BFGS did not converge on these (71.9 at n = 50 after 51 thousand evaluations): bounds were handled by clipping after an unrestricted quasi-Newton step. Variables held at an active bound are now left out of the quasi-Newton model and the search direction.
- **A step into an undefined region** (Table 3, `log_barrier_n` and `sqrt_fit_n`). On `log_barrier_n` (the value is NaN for x <= 0, but the gradient there is finite and zero at x = -1) Minimax's `step` sees only gradients, and a finite zero gradient looks like a stationary point, so the optimizer cannot know the loss is undefined there; `Minimax::report_objective(loss)`, called before `step`, tells it the loss value, and with it Minimax undoes the step and shortens it exactly as for a non-finite gradient. The benchmark calls it, and Minimax Adam reaches the minimum on both sizes (50 and 500). On `sqrt_fit_n` (value and gradient NaN for x < 0) Minimax now undoes the step and shortens it (`nan_recovery_attempts`, default 8): it reaches 0 at n = 100 and 1.09 at n = 1000 after 2000 iterations, still converging because each recovery permanently scales its steps by 0.5. Septima Adam used to stop at the first non-finite value; it now undoes the step, halves the step scale and continues (`nonfinite_retries`, default 8), reaching the minimum on both problems (383 and 400 iterations, gradient under 3e-9). Septima L-BFGS never left the domain: its line search shortens the step. Each change has a regression test.

## Not done

- Torch's optimizers and the MATLAB deep-learning optimizers were not run.
- Without `report_objective` Minimax cannot see an objective that is NaN while its gradient is finite, because `step` receives gradients only; Septima evaluates the objective itself, which is why it recovers there without being told. Minimax's Adam, AdamW, SGD and RMSprop primal methods were not each benchmarked; Septima's two optimizers (Adam and L-BFGS) were.
- MATLAB ran 1000 iterations on `rosenbrock_1000` and Septima 2000; a run with equal budgets would remove that difference.
- Constrained problems with equalities and inequalities of other shapes than the simplex were not run.
