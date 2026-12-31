# Optimization solvers against MATLAB

> Note: the Linux timings in this report were taken before Linux has its own vector paths for elementwise Series operations, so they reflect the plain-loop fallback and will be remeasured after that work lands.

The problems, data, starts and tolerances of [OPTIM_SCIPY_BENCHMARKING.md](OPTIM_SCIPY_BENCHMARKING.md), solved with MATLAB's
Optimization Toolbox, plus the GARCH(1,1) slice of the older Optima clone-parity report. Time is shown beside the objective
each solver reached, and a column flags objectives that differ from pluss's by more than 1e-6 (relative). Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| Source revision | `b719aa5f3` of `main` |
| Machine | One whole compute node of a research cluster, used exclusively by this run: two Intel Xeon Gold 5320 processors (52 cores, 2.2 GHz, 256 GB), Linux 4.18 on x86_64 |
| Pluss build | `pluss` built from this tree, `-O3 -march=native`, gcc 13.2.0 (conda-forge), x86_64; OpenBLAS from dependency pack `deps-7`; CPU only. The scipy figures are those of the [scipy report](OPTIM_SCIPY_BENCHMARKING.md), the same run on the same data. |
| MATLAB | R2023a Update 8 (9.14.0.2891782), run headless with `matlab -batch`; Optimization Toolbox 9.5; default thread count (52 cores were available), no parallel pool |
| Load | None: the node was exclusive, so the times are those of an idle machine. |
| Release difference | R2023a has no `dual-simplex-highs` algorithm for `linprog`, so the rows labelled `matlab linprog dual-simplex` use the older `dual-simplex` of that release; a newer release, which has the HiGHS-based one, would time differently. The macOS report of 2026-12-15 used R2025b. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
export CXXFLAGS="-march=native"          # the build uses -O3; do not leave the conda -O2 flags in CXXFLAGS
P=<tool folder>/pluss; B="--project . --build-dir <build folder> --release"
$P run $B PlussMa/benchmarks/garch_dump.cpp -- /tmp/optim_data
# optim_bench: a one-line script that runs  pluss run $B PlussMa/benchmarks/optim_bench.cpp -- "$@"
python3 -W ignore PlussMa/benchmarks/optim_vs_scipy.py ./optim_bench --work /tmp/optim_data --json optim.json
matlab -batch "addpath('PlussMa/benchmarks'); optim_vs_matlab('/tmp/optim_data','optim_matlab.jsonl')"
$P run $B PlussMa/Math/examples/Numerical/optimization/plussma_optima_clone_parity_bench.cpp > garch_pluss.md
python3 PlussMa/benchmarks/optim_vs_matlab.py optim.json optim_matlab.jsonl --garch garch_pluss.md
```

`optim_vs_matlab.m` reads the same raw float64 files that the scipy runner wrote, so every solver sees identical data
(seed 0). MATLAB solvers: `linprog` (`interior-point`, and the dual simplex: `dual-simplex-highs` where the release has it, otherwise `dual-simplex`), `intlinprog`, `quadprog`, `fzero` in a loop
(bracket `[1, 10]`, `TolX = 1e-12`), `fsolve` with a sparse analytic Jacobian (tolerances 1e-12), `fminunc` (quasi-newton) and
`fmincon` (`sqp` and `interior-point`) with analytic gradients, all at default tolerances unless stated. The GARCH problem
is solved by `fmincon` in the natural parameters (`omega >= 1e-8`, `alpha, beta >= 0`, `alpha + beta <= 0.999`), start
`(0.05 var, 0.15, 0.70)`, 450 iterations, optimality tolerance 1e-6, finite-difference gradients (MATLAB's default); pluss solves the
reparametrised form with exact Series-tape gradients, so the likelihood values match but the work per iteration differs.
`garch_dump.cpp` writes the simulated returns of the clone-parity benchmark (same truth, sizes and seeds); the match of the
objectives to seven digits confirms both sides use the same data. Times are medians of 3 to 20 solves after one warm-up. The
`_tight` rows run pluss's `qp::solve` with tolerances of 1e-9.

Raw output: [`optim_vs_matlab_linux_x86_64_2026-12-29.txt`](../../PlussMa/benchmarks/optim_vs_matlab_linux_x86_64_2026-12-29.txt).

## Results (milliseconds)

| case | solver | ms | objective | converged | vs pluss objective |
|---|---|---:|---:|---|---|
| lp_ipm_50x100 | pluss | 44.55 | -202.1392 | yes |  |
| lp_ipm_50x100 | matlab linprog interior-point | 8.483 | -202.1392 | yes | same |
| lp_ipm_50x100 | scipy highs-ipm | 7.23 | -202.1392 | yes | same |
| lp_simplex_50x100 | pluss | 18.01 | -202.1392 | yes |  |
| lp_simplex_50x100 | matlab linprog dual-simplex | 6.978 | -202.1392 | yes | same |
| lp_simplex_50x100 | scipy highs-ds | 4.758 | -202.1392 | yes | same |
| lp_ipm_200x400 | pluss | 244.8 | -846.95245 | yes |  |
| lp_ipm_200x400 | matlab linprog interior-point | 332.6 | -846.95245 | yes | same |
| lp_ipm_200x400 | scipy highs-ipm | 95.45 | -846.95245 | yes | same |
| lp_simplex_200x400 | pluss | 896.3 | -846.95245 | yes |  |
| lp_simplex_200x400 | matlab linprog dual-simplex | 32.45 | -846.95245 | yes | same |
| lp_simplex_200x400 | scipy highs-ds | 48.89 | -846.95245 | yes | same |
| lp_ipm_500x1000 | pluss | 2376 | -2024.3159 | yes |  |
| lp_ipm_500x1000 | matlab linprog interior-point | 6016 | -2024.3159 | yes | same |
| lp_ipm_500x1000 | scipy highs-ipm | 762.8 | -2024.3159 | yes | same |
| lp_simplex_500x1000 | pluss | 3.392e+04 | -2024.3159 | yes |  |
| lp_simplex_500x1000 | matlab linprog dual-simplex | 231.5 | -2024.3159 | yes | same |
| lp_simplex_500x1000 | scipy highs-ds | 380.5 | -2024.3159 | yes | same |
| milp_knapsack_24 | pluss | 4839 | -712 | yes |  |
| milp_knapsack_24 | matlab intlinprog | 22.96 | -712 | yes | same |
| milp_knapsack_24 | scipy highs | 32.65 | -712 | yes | same |
| milp_knapsack_40 | pluss | 1.545e+04 | -1153 | yes |  |
| milp_knapsack_40 | matlab intlinprog | 7.367 | -1153 | yes | same |
| milp_knapsack_40 | scipy highs | 36.12 | -1153 | yes | same |
| qp_box_50 | pluss | 2.78 | -19.539796 | yes |  |
| qp_box_50 | matlab quadprog | 0.732 | -19.539796 | yes | same |
| qp_box_50 | scipy L-BFGS-B | 1.536 | -19.539796 | yes | same |
| qp_simplex_50 | pluss | 16.72 | -1.7676766 | yes |  |
| qp_simplex_50 | matlab quadprog | 0.714 | -1.7675898 | yes | differs: pluss lower |
| qp_simplex_50 | scipy SLSQP | 2.101 | -1.7675898 | yes | differs: pluss lower |
| qp_box_200 | pluss | 16.93 | -89.264092 | yes |  |
| qp_box_200 | matlab quadprog | 5.495 | -89.264094 | yes | same |
| qp_box_200 | scipy L-BFGS-B | 12.32 | -89.264094 | yes | same |
| qp_simplex_200 | pluss | 584.6 | -3.6233912 | yes |  |
| qp_simplex_200 | matlab quadprog | 5.292 | -3.6223854 | yes | differs: pluss lower |
| qp_simplex_200 | scipy SLSQP | 478 | -3.6223854 | no | differs: pluss lower |
| roots_illinois_1 | pluss | 0.42 | 4.4408921e-16 | yes |  |
| roots_illinois_1 | matlab fzero loop | 0.122 | 3.7747583e-15 | yes | same |
| roots_illinois_1 | scipy brentq loop | 0.01631 | 3.9968029e-15 | yes | same |
| roots_newton_1 | pluss | 0.296 | 2.220446e-16 | yes |  |
| roots_newton_1 | matlab fsolve (sparse Jacobian) | 0.5815 | 1.5278008e-08 | yes | same |
| roots_newton_1 | scipy newton | 0.08469 | 2.220446e-16 | yes | same |
| roots_illinois_1000 | pluss | 18.38 | 2.8421709e-13 | yes |  |
| roots_illinois_1000 | matlab fzero loop | 22.61 | 9.1205266e-10 | yes | same |
| roots_illinois_1000 | scipy brentq loop | 15.58 | 4.4110493e-11 | yes | same |
| roots_newton_1000 | pluss | 1.232 | 5.6843419e-14 | yes |  |
| roots_newton_1000 | matlab fsolve (sparse Jacobian) | 1.409 | 5.1883516e-08 | yes | same |
| roots_newton_1000 | scipy newton | 0.3371 | 5.6843419e-14 | yes | same |
| roots_illinois_100000 | pluss | 1090 | 6.2527761e-13 | yes |  |
| roots_illinois_100000 | matlab fzero loop | 2205 | 1.0571739e-09 | yes | same |
| roots_illinois_100000 | scipy brentq loop | 1556 | 4.456524e-11 | yes | same |
| roots_newton_100000 | pluss | 69.72 | 1.1368684e-13 | yes |  |
| roots_newton_100000 | matlab fsolve (sparse Jacobian) | 90.91 | 1.1527951e-08 | yes | same |
| roots_newton_100000 | scipy newton | 17.45 | 1.1368684e-13 | yes | same |
| rosenbrock_septima_lbfgs_10 | pluss | 43.37 | 1.3619196e-19 | yes |  |
| rosenbrock_septima_lbfgs_10 | matlab fminunc quasi-newton | 3.745 | 4.3787971e-10 | yes | same |
| rosenbrock_septima_lbfgs_10 | scipy L-BFGS-B | 5.299 | 1.0443104e-11 | yes | same |
| rosenbrock_optima_10 | pluss | 21.23 | 1.0601368e-09 | yes |  |
| rosenbrock_optima_10 | matlab fmincon interior-point | 41.42 | 6.3265278e-16 | yes | same |
| rosenbrock_optima_10 | matlab fmincon sqp | 13.12 | 1.7375738e-13 | yes | same |
| rosenbrock_optima_10 | scipy BFGS | 10.89 | 3.9865791 | yes | differs: pluss lower |
| rosenbrock_septima_lbfgs_100 | pluss | 270.4 | 7.0765405e-19 | yes |  |
| rosenbrock_septima_lbfgs_100 | matlab fminunc quasi-newton | 40.98 | 1.5234926e-09 | yes | same |
| rosenbrock_septima_lbfgs_100 | scipy L-BFGS-B | 40.19 | 9.37774e-10 | yes | same |
| rosenbrock_optima_100 | pluss | 963.8 | 2.4116789e-09 | yes |  |
| rosenbrock_optima_100 | matlab fmincon interior-point | 876.8 | 5.2874427e-16 | yes | same |
| rosenbrock_optima_100 | matlab fmincon sqp | 168.4 | 5.434576e-14 | yes | same |
| rosenbrock_optima_100 | scipy BFGS | 167.4 | 5.8213202e-21 | yes | same |
| ball_constrained_10_optima | pluss | 8.83 | 8.5514332 | yes |  |
| ball_constrained_10_optima | matlab fmincon interior-point | 5.024 | 8.5514353 | yes | same |
| ball_constrained_10_optima | matlab fmincon sqp | 1.794 | 8.5514333 | yes | same |
| ball_constrained_10_optima | scipy SLSQP | 0.4481 | 8.5514333 | yes | same |
| qp_simplex_50_tight | pluss | 27.83 | -1.7675899 | yes |  |
| qp_simplex_200_tight | pluss | 1072 | -3.6223864 | yes |  |
| garch11_40 | pluss InternalProtocol | 83.23 | 13.763176 | yes |  |
| garch11_40 | pluss SequentialQP | 169.9 | 13.763136 | yes |  |
| garch11_40 | matlab fmincon interior-point | 12.57 | 13.763138 | yes | same |
| garch11_40 | matlab fmincon sqp | 2.265 | 13.763136 | yes | same |
| garch11_200 | pluss InternalProtocol | 424.3 | 67.826185 | yes |  |
| garch11_200 | pluss SequentialQP | 412.1 | 67.826185 | yes |  |
| garch11_200 | matlab fmincon interior-point | 13.2 | 67.826185 | yes | same |
| garch11_200 | matlab fmincon sqp | 6.602 | 67.826185 | yes | same |
| garch11_800 | pluss InternalProtocol | 1731 | 342.30067 | yes |  |
| garch11_800 | pluss SequentialQP | 1736 | 342.30067 | yes |  |
| garch11_800 | matlab fmincon interior-point | 20.04 | 342.30067 | yes | same |
| garch11_800 | matlab fmincon sqp | 7.874 | 342.30067 | yes | same |

## Accuracy: where the answers differ

- **Simplex-constrained quadratic program.** At its default tolerances (1e-6) pluss's `qp::solve` returns -1.76768 (n = 50) and -3.62339 (n = 200); `quadprog` and the tight-tolerance pluss run agree on -1.76759 and -3.62239. The default answer is lower only because the constraints are met to the default tolerance (5e-5 and 3e-4 relative to the exact minimum). With tolerances of 1e-9 pluss matches MATLAB to 4e-8 and 3e-7 and takes 28 ms and 1.07 s.
- **Rosenbrock, `optima`.** Converges on both sizes, to 1.1e-9 (10 variables) and 2.4e-9 (100 variables), against 1.7e-13 (sqp) and 6e-16 (interior-point) at 10 variables and 5e-14 and 5e-16 at 100: converged, but several orders less tight than MATLAB at the same default tolerance.
- **`septima` L-BFGS** reaches 1.4e-19 (10 variables) and 7e-19 (100), tighter than `fminunc` (4e-10, 2e-9).
- **Roots.** pluss residuals are 2e-16 to 6e-13; `fsolve` stops near 1e-8 to 5e-8 and `fzero` at 4e-15 to 1e-9 at the tolerances above.
- Linear programs, knapsacks, the box-constrained quadratic program, the ball-constrained problem and all three GARCH tiers agree with MATLAB to the printed digits (the ball problem to 2.5e-7 with interior-point).

## Speed

- **linprog interior point:** MATLAB is 5.3 times faster at 50 x 100 (8.5 ms against 45 ms); pluss is 1.4 times faster at 200 x 400 (245 ms against 333 ms) and 2.5 times faster at 500 x 1000 (2.4 s against 6.0 s).
- **Simplex:** MATLAB's dual simplex is 2.6 times faster at 50 x 100, 28 times at 200 x 400 and 147 times at 500 x 1000 (232 ms against 34 s).
- **Integer programs:** `intlinprog` takes 23 ms and 7.4 ms; pluss takes 4.8 s and 15 s (210 and 2 100 times slower).
- **Quadratic programs:** box, `quadprog` is 3.8 times faster at n = 50 and 3.1 times at n = 200; simplex, `quadprog` is 23 times (n = 50) and 110 times (n = 200) faster than pluss at its default tolerance.
- **Roots:** batched `illinois` is 3.4 times slower than a `fzero` loop for one lane, 1.2 times faster at 1 000 lanes and 2.0 times faster at 100 000; pluss `newton` beats `fsolve` by 2.0 times, 1.1 times and 1.3 times at 1, 1 000 and 100 000 lanes.
- **Smooth minimisation:** `septima` is 12 times (n = 10) and 6.6 times (n = 100) slower than `fminunc`; `optima` is 1.6 times slower than `fmincon` sqp at n = 10 (21 ms against 13 ms) and 2 times faster than interior-point (41 ms); at n = 100 it is 5.7 times slower than sqp (964 ms against 168 ms) and level with interior-point (877 ms).
- **Ball-constrained:** pluss 8.8 ms against 1.8 ms (sqp) and 5.0 ms (interior-point).
- **GARCH:** `fmincon` sqp finishes in 2.3, 6.6 and 7.9 ms for N = 40, 200 and 800; pluss's `SequentialQP` takes 170, 412 and 1 736 ms, so MATLAB is 75, 62 and 220 times faster; against `interior-point` (13, 13 and 20 ms) pluss's `InternalProtocol` (83, 424 and 1 731 ms) is 6.6, 32 and 86 times slower. The pluss cost grows with the series length because the likelihood recurrence is recorded step by step on the tape.

## Older MATLAB-style reports

The three `OPTIMA_*` reports and `OPTIMIZER_BENCHMARKING.md` came from reference notes and scripts that are not in this repository.
Their GARCH(1,1) slice (N = 40, 200, 800) is re-measured above with a new MATLAB script on identical data. The structured and
pathology reports, the working-set benchmark, and the `septima` against `torch::optim::LBFGS` reproduction were **not** re-measured:
no script for them exists here. The repository's MATLAB accuracy scripts (`verification/constrained_parity/hs_parity.m`,
`verification/ngarch_fit/matlab_fit.m`) were not run for this report; `random_qp_parity.m` is run in [OPTIMA_VS_FMINCON_BENCHMARKING.md](OPTIMA_VS_FMINCON_BENCHMARKING.md).

## Not measured

MATLAB's `ga`, `patternsearch` and `fminsearch` against the derivative-free solvers; `lsqnonlin`; sparse and NETLIB-scale linear
programs; warm starts; multi-start; and thread-count effects.
