# Optimization solvers against scipy.optimize

`linprog`, `milp`, `qp`, `roots`, `septima` and `optima` timed on problems that scipy.optimize also solves, with the objective
each solver reached printed beside the time so a fast wrong answer shows. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| Source revision | `2517c7382` plus the uncommitted work of other sessions in the shared checkout (this report's programs are the only change measured here) |
| Machine | Apple M1 Pro, 10 cores (8 performance + 2 efficiency), 16 GB, macOS 27.2.1 |
| Build | `build_cpp_env`, Release (`-O3 -DNDEBUG`), Apple clang 21.0.0, arm64; CPU only |
| Python side | `cpp_env` python 3.12: scipy 1.17.1 (HiGHS for linprog and milp), numpy 2.4.3 |
| Load | Other sessions were using the machine; the load average was 3 to 7 during the runs. Treat ratios near 1 as ties and re-run on an idle machine before quoting a small difference. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
tools/build_benchmark.sh PlussMa/benchmarks/optim_bench.cpp build_cpp_env/optim_bench
python3 -W ignore PlussMa/benchmarks/optim_vs_scipy.py build_cpp_env/optim_bench --work /tmp/optim_data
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

Raw output: [`optim_vs_scipy_darwin_arm64_2026-12-15.txt`](optim_vs_scipy_darwin_arm64_2026-12-15.txt).

## Results (milliseconds)

| case | solver | ms | objective | iterations | converged |
|---|---|---:|---:|---:|---|
| lp_ipm_50x100 | pluss | 36.97 | -202.1392 | 13 | yes |
| lp_ipm_50x100 | scipy highs-ipm | 4.57 | -202.1392 | 11 | yes |
| lp_simplex_50x100 | pluss | 11.58 | -202.1392 | 362 | yes |
| lp_simplex_50x100 | scipy highs-ds | 2.874 | -202.1392 | 50 | yes |
| lp_ipm_200x400 | pluss | 124.2 | -846.95245 | 16 | yes |
| lp_ipm_200x400 | scipy highs-ipm | 62.63 | -846.95245 | 13 | yes |
| lp_simplex_200x400 | pluss | 478.9 | -846.95245 | 5502 | yes |
| lp_simplex_200x400 | scipy highs-ds | 29.89 | -846.95245 | 145 | yes |
| lp_ipm_500x1000 | pluss | 734.5 | -2024.3159 | 22 | yes |
| lp_ipm_500x1000 | scipy highs-ipm | 542.2 | -2024.3159 | 17 | yes |
| lp_simplex_500x1000 | pluss | 2.021e+04 | -2024.3159 | 38390 | yes |
| lp_simplex_500x1000 | scipy highs-ds | 232.5 | -2024.3159 | 383 | yes |
| milp_knapsack_24 | pluss | 3292 | -712 | 1355 | yes |
| milp_knapsack_24 | scipy highs | 25.58 | -712 | 1 | yes |
| milp_knapsack_40 | pluss | 9204 | -1153 | 3777 | yes |
| milp_knapsack_40 | scipy highs | 33.12 | -1153 | 1 | yes |
| qp_box_50 | pluss | 1.632 | -19.539796 | 30 | yes |
| qp_box_50 | scipy L-BFGS-B | 2.472 | -19.539796 | 30 | yes |
| qp_simplex_50 | pluss | 7.927 | -1.7715852 | 180 | yes |
| qp_simplex_50 | scipy SLSQP | 1.786 | -1.7675898 | 5 | yes |
| qp_box_200 | pluss | 11.71 | -89.264092 | 30 | yes |
| qp_box_200 | scipy L-BFGS-B | 3.794 | -89.264094 | 32 | yes |
| qp_simplex_200 | pluss | 128.2 | -3.698218 | 980 | yes |
| qp_simplex_200 | scipy SLSQP | 127.5 | -3.6223854 | 12 | yes |
| roots_illinois_1 | pluss | 0.4025 | 4.4408921e-16 | 16 | yes |
| roots_illinois_1 | scipy brentq loop | 0.01008 | 3.7747583e-15 | 0 | yes |
| roots_newton_1 | pluss | 0.2969 | 2.220446e-16 | 16 | yes |
| roots_newton_1 | scipy newton | 0.09092 | 2.220446e-16 | 0 | yes |
| roots_illinois_1000 | pluss | 10.58 | 2.8421709e-13 | 200 | yes |
| roots_illinois_1000 | scipy brentq loop | 9.906 | 4.4110493e-11 | 0 | yes |
| roots_newton_1000 | pluss | 0.5823 | 5.6843419e-14 | 16 | yes |
| roots_newton_1000 | scipy newton | 0.2168 | 5.6843419e-14 | 0 | yes |
| roots_illinois_100000 | pluss | 555.2 | 6.2527761e-13 | 200 | yes |
| roots_illinois_100000 | scipy brentq loop | 985.9 | 4.456524e-11 | 0 | yes |
| roots_newton_100000 | pluss | 28.77 | 1.1368684e-13 | 16 | yes |
| roots_newton_100000 | scipy newton | 14.7 | 5.6843419e-14 | 0 | yes |
| rosenbrock_septima_lbfgs_10 | pluss | 49.54 | 5.3404276e-20 | 108 | yes |
| rosenbrock_septima_lbfgs_10 | scipy L-BFGS-B | 6.932 | 1.0440877e-11 | 88 | yes |
| rosenbrock_optima_10 | pluss | 13.25 | 1.8023062e-07 | 72 | yes |
| rosenbrock_optima_10 | scipy BFGS | 4.462 | 3.9865791 | 86 | yes |
| rosenbrock_septima_lbfgs_100 | pluss | 300.3 | 1.1389588e-18 | 605 | yes |
| rosenbrock_septima_lbfgs_100 | scipy L-BFGS-B | 51.04 | 6.0936048e-10 | 613 | yes |
| rosenbrock_optima_100 | pluss | 96.04 | 82.327192 | 100 | no |
| rosenbrock_optima_100 | scipy BFGS | 291.9 | 3.9881872e-19 | 658 | yes |
| ball_constrained_10_optima | pluss | 1.161 | 8.5514332 | 3 | yes |
| ball_constrained_10_optima | scipy SLSQP | 0.9788 | 8.5514333 | 8 | yes |

## Reading the table

Every linear and integer program reaches the same objective as HiGHS. Pluss is slower on all of them:
- interior point is 1.3 to 8 times slower (50 x 100: 37 ms against 4.6 ms; 500 x 1000: 735 ms against 542 ms), the gap narrowing as the problem grows;
- simplex is 4 times slower at 50 x 100 and 87 times slower at 500 x 1000 (20 s against 0.23 s; 38 390 pivots against 383);
- the knapsack searches take 3.3 s and 9.2 s against 26 ms and 33 ms (1 355 and 3 777 nodes against HiGHS's cuts and presolve).

Quadratic programs: the box-constrained problem matches L-BFGS-B's objective and is faster at n = 50 (1.6 against 2.5 ms) and slower at n = 200 (11.7 against 3.8 ms). On the simplex-constrained problem pluss reaches a lower objective than SLSQP (-1.7716 against -1.7676 at n = 50, -3.698 against -3.622 at n = 200); SLSQP stopped early at its tolerance, so the time comparison there is not like-for-like (pluss 7.9 ms against 1.8 ms at n = 50, level at n = 200).

Roots: for one lane pluss is slower (0.4 ms against 0.01 ms for brentq, call overhead). With many lanes the batched solve wins against a Python loop of brentq (555 ms against 986 ms at 100 000 lanes, with a smaller residual), but the vectorised scipy `newton` is 2 to 3.3 times faster than pluss `newton` at every size.

Smooth minimisation: `septima` with L-BFGS reaches a far smaller objective than scipy's `L-BFGS-B` (5e-20 against 1e-11 at n = 10) but takes 7 times (n = 10) and 5.9 times (n = 100) longer. `optima` converges on the 10-variable Rosenbrock (objective 2e-7) where scipy's `BFGS` stops in a local minimum at 3.99; on the 100-variable problem `optima` does not converge within its 100 iterations (objective 82) while `BFGS` does. On the constrained ball problem both agree and the times are level.

## The older MATLAB-style reports

[OPTIMA_CLONE_PARITY_BENCHMARKING.md](OPTIMA_CLONE_PARITY_BENCHMARKING.md), the structured and pathology reports and
[OPTIMIZER_BENCHMARKING.md](OPTIMIZER_BENCHMARKING.md) were written against MATLAB-style baselines. MATLAB and Octave are not
installed on this machine, so **no comparison with MATLAB was run** and none of those baselines was re-measured. Only the
standing GARCH slice was re-run with the existing `plussma_optima_clone_parity_bench` (same executable, current source):

| N | Solver | Exit | Iterations | Objective | Time ms |
|---:|---|---|---:|---:|---:|
| 40 | SequentialQP | Converged | 40 | 13.763136 | 172 |
| 40 | InternalProtocol | Converged | 16 | 13.763176 | 82 |
| 40 | NelderMead | Converged | 419 | 13.763136 | 458 |
| 40 | DE_PRMM | Converged | 25 | 13.763136 | 597 |
| 200 | SequentialQP | Converged | 16 | 67.826185 | 472 |
| 200 | InternalProtocol | Converged | 15 | 67.826185 | 471 |
| 800 | SequentialQP | Converged | 21 | 342.300668 | 2 201 |
| 800 | InternalProtocol | Converged | 20 | 342.300668 | 2 175 |

The older report says tiers above N = 40 were too slow for a standing run; N = 200 and N = 800 now complete in under 2.5 s.
Not re-run: the structured, pathology and working-set benchmarks, `septima` against `torch::optim::LBFGS` (the downstream
reproduction in `OPTIMIZER_BENCHMARKING.md`), the derivative-free solvers against scipy's `differential_evolution` and
`minimize(method="Nelder-Mead")`, and any constrained nonlinear problem beyond the one above.

## Not measured

Sparse linear programs and the NETLIB set (a separate verification exists under the linear-programming stack), warm-started
solves, scipy's `trust-constr`, `least_squares`, `root` and `fsolve`, thread-count effects, and Float32.
