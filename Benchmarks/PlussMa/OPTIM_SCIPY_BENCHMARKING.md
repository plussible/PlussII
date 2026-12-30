# Optimization solvers against scipy.optimize

> Note: the Linux timings in this report were taken before Linux has its own vector paths for elementwise Series operations, so they reflect the plain-loop fallback and will be remeasured after that work lands.

`linprog`, `milp`, `qp`, `roots`, `septima` and `optima` timed on problems that scipy.optimize also solves, with the objective
each solver reached printed beside the time so a fast wrong answer shows. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| Source revision | `b719aa5f3` of `main` |
| Machine | One whole compute node of a research cluster, used exclusively by this run: two Intel Xeon Gold 5320 processors (52 cores, 2.2 GHz, 256 GB), Linux 4.18 on x86_64 |
| Build | `pluss` built from this tree, `-O3 -march=native`, gcc 13.2.0 (conda-forge), x86_64; OpenBLAS from dependency pack `deps-7`; CPU only |
| Python side | `cpp_env` python 3.12: scipy 1.18.1 (HiGHS for linprog and milp), numpy 2.2.2 |
| Load | None: the node was exclusive, so the times are those of an idle machine. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
export CXXFLAGS="-march=native"          # the build uses -O3; do not leave the conda -O2 flags in CXXFLAGS
# optim_bench: a one-line script that runs  pluss run --project . --build-dir <build folder> --release PlussMa/benchmarks/optim_bench.cpp -- "$@"
python3 -W ignore PlussMa/benchmarks/optim_vs_scipy.py ./optim_bench --work /tmp/optim_data --json optim.json
```

`--only lp_ipm_200x400,qp_box_50` runs chosen cases; `--json out.json` saves the numbers. Times are medians in milliseconds of
3 to 20 solves after one warm-up solve (the 100 000-lane brentq loop is a single pass).

Problems (seed 0):
- `lp_*`: minimise `c.x` subject to `A x <= b`, `0 <= x <= 10`, `A` dense uniform(0, 1), `b = A x0 + slack` so the problem is feasible; 50 x 100, 200 x 400 and 500 x 1000 (rows x columns). `ipm` is `Method::InteriorPoint` against `highs-ipm`; `simplex` is `Method::Simplex` against `highs-ds`.
- `milp_knapsack_*`: 0/1 knapsack with 24 and 40 items, capacity half the total cost, against `scipy.optimize.milp`.
- `qp_box_*` (`-1 <= x <= 1`) and `qp_simplex_*` (`sum x = 1`, `x >= 0`): `0.5 x'Px + q'x` with `P = M'M/n + 0.1 I`, n = 50 and 200. scipy has no quadratic-programming routine, so the comparators are `L-BFGS-B` (box) and `SLSQP` (simplex), both given the exact gradient.
- `roots_*`: `x^3 - x - k = 0` for 1, 1 000 and 100 000 values of k at once. `illinois` (a bracketing method, `[1, 10]`) is compared with a Python loop of `brentq`; `newton` with its derivative is compared with the vectorised `scipy.optimize.newton`. Series solves every lane in one call.
- `rosenbrock_*`: n = 10 and 100, start alternating -1.2 and 1. `septima` with L-BFGS against scipy `L-BFGS-B`; `optima` against scipy `BFGS`. Gradients come from the Series tape for pluss and are analytic for scipy.
- `ball_constrained_10`: the point of the unit ball closest to a point outside it, `optima` with a nonlinear inequality against `SLSQP`.

Raw output: [`optim_vs_scipy_linux_x86_64_2026-12-29.txt`](../../PlussMa/benchmarks/optim_vs_scipy_linux_x86_64_2026-12-29.txt).

## Results (milliseconds)

| case | solver | ms | objective | iterations | converged |
|---|---|---:|---:|---:|---|
| lp_ipm_50x100 | pluss | 44.55 | -202.1392 | 13 | yes |
| lp_ipm_50x100 | scipy highs-ipm | 7.23 | -202.1392 | 11 | yes |
| lp_simplex_50x100 | pluss | 18.01 | -202.1392 | 362 | yes |
| lp_simplex_50x100 | scipy highs-ds | 4.758 | -202.1392 | 50 | yes |
| lp_ipm_200x400 | pluss | 244.8 | -846.95245 | 16 | yes |
| lp_ipm_200x400 | scipy highs-ipm | 95.45 | -846.95245 | 13 | yes |
| lp_simplex_200x400 | pluss | 896.3 | -846.95245 | 5502 | yes |
| lp_simplex_200x400 | scipy highs-ds | 48.89 | -846.95245 | 145 | yes |
| lp_ipm_500x1000 | pluss | 2376 | -2024.3159 | 22 | yes |
| lp_ipm_500x1000 | scipy highs-ipm | 762.8 | -2024.3159 | 17 | yes |
| lp_simplex_500x1000 | pluss | 3.392e+04 | -2024.3159 | 38390 | yes |
| lp_simplex_500x1000 | scipy highs-ds | 380.5 | -2024.3159 | 383 | yes |
| milp_knapsack_24 | pluss | 4839 | -712 | 1355 | yes |
| milp_knapsack_24 | scipy highs | 32.65 | -712 | 1 | yes |
| milp_knapsack_40 | pluss | 1.545e+04 | -1153 | 3777 | yes |
| milp_knapsack_40 | scipy highs | 36.12 | -1153 | 1 | yes |
| qp_box_50 | pluss | 2.78 | -19.539796 | 40 | yes |
| qp_box_50 | scipy L-BFGS-B | 1.536 | -19.539796 | 30 | yes |
| qp_simplex_50 | pluss | 16.72 | -1.7676766 | 290 | yes |
| qp_simplex_50 | scipy SLSQP | 2.101 | -1.7675898 | 5 | yes |
| qp_box_200 | pluss | 16.93 | -89.264092 | 30 | yes |
| qp_box_200 | scipy L-BFGS-B | 12.32 | -89.264094 | 32 | yes |
| qp_simplex_200 | pluss | 584.6 | -3.6233912 | 2080 | yes |
| qp_simplex_200 | scipy SLSQP | 478 | -3.6223854 | 13 | no |
| roots_illinois_1 | pluss | 0.42 | 4.4408921e-16 | 16 | yes |
| roots_illinois_1 | scipy brentq loop | 0.01631 | 3.9968029e-15 | 0 | yes |
| roots_newton_1 | pluss | 0.296 | 2.220446e-16 | 16 | yes |
| roots_newton_1 | scipy newton | 0.08469 | 2.220446e-16 | 0 | yes |
| roots_illinois_1000 | pluss | 18.38 | 2.8421709e-13 | 200 | yes |
| roots_illinois_1000 | scipy brentq loop | 15.58 | 4.4110493e-11 | 0 | yes |
| roots_newton_1000 | pluss | 1.232 | 5.6843419e-14 | 16 | yes |
| roots_newton_1000 | scipy newton | 0.3371 | 5.6843419e-14 | 0 | yes |
| roots_illinois_100000 | pluss | 1090 | 6.2527761e-13 | 200 | yes |
| roots_illinois_100000 | scipy brentq loop | 1556 | 4.456524e-11 | 0 | yes |
| roots_newton_100000 | pluss | 69.72 | 1.1368684e-13 | 16 | yes |
| roots_newton_100000 | scipy newton | 17.45 | 1.1368684e-13 | 0 | yes |
| rosenbrock_septima_lbfgs_10 | pluss | 43.37 | 1.3619196e-19 | 108 | yes |
| rosenbrock_septima_lbfgs_10 | scipy L-BFGS-B | 5.299 | 1.0443104e-11 | 88 | yes |
| rosenbrock_optima_10 | pluss | 21.23 | 1.0601368e-09 | 78 | yes |
| rosenbrock_optima_10 | scipy BFGS | 10.89 | 3.9865791 | 86 | yes |
| rosenbrock_septima_lbfgs_100 | pluss | 270.4 | 7.0765405e-19 | 606 | yes |
| rosenbrock_septima_lbfgs_100 | scipy L-BFGS-B | 40.19 | 9.37774e-10 | 613 | yes |
| rosenbrock_optima_100 | pluss | 963.8 | 2.4116789e-09 | 512 | yes |
| rosenbrock_optima_100 | scipy BFGS | 167.4 | 5.8213202e-21 | 651 | yes |
| ball_constrained_10_optima | pluss | 8.83 | 8.5514332 | 22 | yes |
| ball_constrained_10_optima | scipy SLSQP | 0.4481 | 8.5514333 | 8 | yes |
| qp_simplex_50_tight | pluss | 27.83 | -1.7675899 | 490 | yes |
| qp_simplex_200_tight | pluss | 1072 | -3.6223864 | 3840 | yes |

## Reading the table

Every linear and integer program reaches the same objective as HiGHS. Pluss is slower on all of them:
- interior point is 6.2 times slower at 50 x 100 (45 ms against 7.2 ms), 2.6 times at 200 x 400 (245 ms against 95 ms) and 3.1 times at 500 x 1000 (2.4 s against 0.76 s);
- simplex is 3.8 times slower at 50 x 100, 18 times at 200 x 400 and 89 times slower at 500 x 1000 (34 s against 0.38 s; 38 390 pivots against 383);
- the knapsack searches take 4.8 s and 15 s against 33 ms and 36 ms (1 355 and 3 777 nodes against HiGHS's cuts and presolve).

Quadratic programs: the box-constrained problem matches L-BFGS-B's objective and is slower (2.8 ms against 1.5 ms at n = 50, 17 ms against 12 ms at n = 200). On the simplex-constrained problem pluss's default answer is lower than SLSQP's (-1.76768 against -1.76759 at n = 50, -3.62339 against -3.62239 at n = 200), by 5e-5 and 3e-4 relative: it is lower because the constraints are met only to the default tolerance of `1e-6`. The `_tight` rows, run with tolerances of `1e-9`, give -1.7675899 and -3.6223864, which agree with SLSQP to 4e-8 and 3e-7. SLSQP reports that it did not converge at n = 200 (it stops at -3.6223854 after its iteration limit), so the time there is not like-for-like.

Roots: for one lane pluss is slower (0.42 ms against 0.016 ms for brentq, call overhead) and the two are level at 1 000 lanes. With 100 000 lanes the batched solve wins against a Python loop of brentq (1.09 s against 1.56 s, with a residual of 6e-13 against 4e-11), but the vectorised scipy `newton` is 3.5 to 4 times faster than pluss `newton` at every size.

Smooth minimisation: `septima` with L-BFGS reaches a far smaller objective than scipy's `L-BFGS-B` (1e-19 against 1e-11 at n = 10, 7e-19 against 9e-10 at n = 100) but takes 8.2 times (n = 10) and 6.7 times (n = 100) longer. `optima` converges on the 10-variable Rosenbrock to 1e-9 where scipy's `BFGS` stops at 3.99, a different local minimum, and takes twice as long (21 ms against 11 ms); on the 100-variable problem both converge (2e-9 against 6e-21) and `optima` needs 964 ms against 167 ms. On the constrained ball problem both reach 8.5514 and `optima` takes 8.8 ms against 0.45 ms (22 iterations against 8).

## MATLAB

The same problems against MATLAB's Optimization Toolbox, and the GARCH slice of the older Optima clone-parity report, are in
[OPTIM_MATLAB_BENCHMARKING.md](OPTIM_MATLAB_BENCHMARKING.md). That report also lists which older MATLAB-style baselines could not be re-measured.

## Not measured

Sparse linear programs and the NETLIB set (a separate verification exists under the linear-programming stack), warm-started
solves, scipy's `trust-constr`, `least_squares`, `root` and `fsolve`, thread-count effects, and Float32.
