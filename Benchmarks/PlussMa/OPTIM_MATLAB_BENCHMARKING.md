# Optimization solvers against MATLAB

The problems, data, starts and tolerances of [OPTIM_SCIPY_BENCHMARKING.md](OPTIM_SCIPY_BENCHMARKING.md), solved with MATLAB's
Optimization Toolbox, plus the GARCH(1,1) slice of the older Optima clone-parity report. Time is shown beside the objective
each solver reached, and a column flags objectives that differ from pluss's by more than 1e-6 (relative). Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1 |
| Pluss build | `build_cpp_env`, Release (`-O3`), Apple clang 21.0.0, CPU only; pluss and scikit-learn/scipy/torch figures are those of the earlier report run on the same data |
| MATLAB | R2025b Update 4 (25.2.0.3150157), run headless with `matlab -batch`; Optimization Toolbox 25.2; default thread count (10), no parallel pool |
| Load | Other sessions were using the machine; treat ratios near 1 as ties. MATLAB was run with nothing else of mine running. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
tools/build_benchmark.sh PlussMa/benchmarks/optim_bench.cpp build_cpp_env/optim_bench
tools/build_benchmark.sh PlussMa/benchmarks/garch_dump.cpp build_cpp_env/garch_dump
python3 -W ignore PlussMa/benchmarks/optim_vs_scipy.py build_cpp_env/optim_bench --work /tmp/optim_data --json /tmp/optim.json
build_cpp_env/garch_dump /tmp/optim_data
/Applications/MATLAB_R2025b.app/bin/matlab -batch "addpath('PlussMa/benchmarks'); optim_vs_matlab('/tmp/optim_data','/tmp/optim_matlab.jsonl')"
build_cpp_env/PlussMa/Math/examples/Numerical/optimization/plussma_optima_clone_parity_bench > /tmp/garch_pluss.md
python3 PlussMa/benchmarks/optim_vs_matlab.py /tmp/optim.json /tmp/optim_matlab.jsonl --garch /tmp/garch_pluss.md
```

`optim_vs_matlab.m` reads the same raw float64 files that the scipy runner wrote, so every solver sees identical data
(seed 0). MATLAB solvers: `linprog` (`interior-point`, and `dual-simplex-highs`), `intlinprog`, `quadprog`, `fzero` in a loop
(bracket `[1, 10]`, `TolX = 1e-12`), `fsolve` with a sparse analytic Jacobian (tolerances 1e-12), `fminunc` (quasi-newton) and
`fmincon` (`sqp` and `interior-point`) with analytic gradients, all at default tolerances unless stated. The GARCH problem
is solved by `fmincon` in the natural parameters (`omega >= 1e-8`, `alpha, beta >= 0`, `alpha + beta <= 0.999`), start
`(0.05 var, 0.15, 0.70)`, 450 iterations, optimality tolerance 1e-6, finite-difference gradients (MATLAB's default); pluss solves the
reparametrised form with exact Series-tape gradients, so the likelihood values match but the work per iteration differs.
`garch_dump.cpp` writes the simulated returns of the clone-parity benchmark (same truth, sizes and seeds); the match of the
objectives to seven digits confirms both sides use the same data. Times are medians of 3 to 20 solves after one warm-up. The
`_tight` rows run pluss's `qp::solve` with tolerances of 1e-9.

Raw output: [`optim_vs_matlab_darwin_arm64_2026-12-15.txt`](../../PlussMa/benchmarks/optim_vs_matlab_darwin_arm64_2026-12-15.txt).

## Results (milliseconds)

| case | solver | ms | objective | converged | vs pluss objective |
|---|---|---:|---:|---|---|
| lp_ipm_50x100 | pluss | 36.97 | -202.1392 | yes |  |
| lp_ipm_50x100 | matlab linprog interior-point | 11.04 | -202.1392 | yes | same |
| lp_ipm_50x100 | scipy highs-ipm | 4.57 | -202.1392 | yes | same |
| lp_simplex_50x100 | pluss | 11.58 | -202.1392 | yes |  |
| lp_simplex_50x100 | matlab linprog dual-simplex | 13.94 | -202.1392 | yes | same |
| lp_simplex_50x100 | scipy highs-ds | 2.874 | -202.1392 | yes | same |
| lp_ipm_200x400 | pluss | 124.2 | -846.95245 | yes |  |
| lp_ipm_200x400 | matlab linprog interior-point | 219.6 | -846.95245 | yes | same |
| lp_ipm_200x400 | scipy highs-ipm | 62.63 | -846.95245 | yes | same |
| lp_simplex_200x400 | pluss | 478.9 | -846.95245 | yes |  |
| lp_simplex_200x400 | matlab linprog dual-simplex | 26.62 | -846.95245 | yes | same |
| lp_simplex_200x400 | scipy highs-ds | 29.89 | -846.95245 | yes | same |
| lp_ipm_500x1000 | pluss | 734.5 | -2024.3159 | yes |  |
| lp_ipm_500x1000 | matlab linprog interior-point | 3446 | -2024.3159 | yes | same |
| lp_ipm_500x1000 | scipy highs-ipm | 542.2 | -2024.3159 | yes | same |
| lp_simplex_500x1000 | pluss | 2.021e+04 | -2024.3159 | yes |  |
| lp_simplex_500x1000 | matlab linprog dual-simplex | 154.8 | -2024.3159 | yes | same |
| lp_simplex_500x1000 | scipy highs-ds | 232.5 | -2024.3159 | yes | same |
| milp_knapsack_24 | pluss | 3292 | -712 | yes |  |
| milp_knapsack_24 | matlab intlinprog | 22.76 | -712 | yes | same |
| milp_knapsack_24 | scipy highs | 25.58 | -712 | yes | same |
| milp_knapsack_40 | pluss | 9204 | -1153 | yes |  |
| milp_knapsack_40 | matlab intlinprog | 14.69 | -1153 | yes | same |
| milp_knapsack_40 | scipy highs | 33.12 | -1153 | yes | same |
| qp_box_50 | pluss | 1.632 | -19.539796 | yes |  |
| qp_box_50 | matlab quadprog | 2.734 | -19.539796 | yes | same |
| qp_box_50 | scipy L-BFGS-B | 2.472 | -19.539796 | yes | same |
| qp_simplex_50 | pluss | 7.927 | -1.7715852 | yes |  |
| qp_simplex_50 | matlab quadprog | 1.872 | -1.7675898 | yes | differs: pluss lower |
| qp_simplex_50 | scipy SLSQP | 1.786 | -1.7675898 | yes | differs: pluss lower |
| qp_box_200 | pluss | 11.71 | -89.264092 | yes |  |
| qp_box_200 | matlab quadprog | 4.237 | -89.264094 | yes | same |
| qp_box_200 | scipy L-BFGS-B | 3.794 | -89.264094 | yes | same |
| qp_simplex_200 | pluss | 128.2 | -3.698218 | yes |  |
| qp_simplex_200 | matlab quadprog | 4.587 | -3.6223854 | yes | differs: pluss lower |
| qp_simplex_200 | scipy SLSQP | 127.5 | -3.6223854 | yes | differs: pluss lower |
| roots_illinois_1 | pluss | 0.4025 | 4.4408921e-16 | yes |  |
| roots_illinois_1 | matlab fzero loop | 1.067 | 3.7747583e-15 | yes | same |
| roots_illinois_1 | scipy brentq loop | 0.01008 | 3.7747583e-15 | yes | same |
| roots_newton_1 | pluss | 0.2969 | 2.220446e-16 | yes |  |
| roots_newton_1 | matlab fsolve (sparse Jacobian) | 3.79 | 1.5278008e-08 | yes | same |
| roots_newton_1 | scipy newton | 0.09092 | 2.220446e-16 | yes | same |
| roots_illinois_1000 | pluss | 10.58 | 2.8421709e-13 | yes |  |
| roots_illinois_1000 | matlab fzero loop | 11.31 | 9.1205266e-10 | yes | same |
| roots_illinois_1000 | scipy brentq loop | 9.906 | 4.4110493e-11 | yes | same |
| roots_newton_1000 | pluss | 0.5823 | 5.6843419e-14 | yes |  |
| roots_newton_1000 | matlab fsolve (sparse Jacobian) | 2.548 | 5.1883516e-08 | yes | same |
| roots_newton_1000 | scipy newton | 0.2168 | 5.6843419e-14 | yes | same |
| roots_illinois_100000 | pluss | 555.2 | 6.2527761e-13 | yes |  |
| roots_illinois_100000 | matlab fzero loop | 1056 | 1.0571739e-09 | yes | same |
| roots_illinois_100000 | scipy brentq loop | 985.9 | 4.456524e-11 | yes | same |
| roots_newton_100000 | pluss | 28.77 | 1.1368684e-13 | yes |  |
| roots_newton_100000 | matlab fsolve (sparse Jacobian) | 43.25 | 1.1527951e-08 | yes | same |
| roots_newton_100000 | scipy newton | 14.7 | 5.6843419e-14 | yes | same |
| rosenbrock_septima_lbfgs_10 | pluss | 49.54 | 5.3404276e-20 | yes |  |
| rosenbrock_septima_lbfgs_10 | matlab fminunc quasi-newton | 10.18 | 4.3787971e-10 | yes | same |
| rosenbrock_septima_lbfgs_10 | scipy L-BFGS-B | 6.932 | 1.0440877e-11 | yes | same |
| rosenbrock_optima_10 | pluss | 13.25 | 1.8023062e-07 | yes |  |
| rosenbrock_optima_10 | matlab fmincon interior-point | 55.94 | 6.3266649e-16 | yes | same |
| rosenbrock_optima_10 | matlab fmincon sqp | 11.82 | 1.7375672e-13 | yes | same |
| rosenbrock_optima_10 | scipy BFGS | 4.462 | 3.9865791 | yes | differs: pluss lower |
| rosenbrock_septima_lbfgs_100 | pluss | 300.3 | 1.1389588e-18 | yes |  |
| rosenbrock_septima_lbfgs_100 | matlab fminunc quasi-newton | 24.09 | 4.8672633e-11 | yes | same |
| rosenbrock_septima_lbfgs_100 | scipy L-BFGS-B | 51.04 | 6.0936048e-10 | yes | same |
| rosenbrock_optima_100 | pluss | 96.04 | 82.327192 | no |  |
| rosenbrock_optima_100 | matlab fmincon interior-point | 487.3 | 3.1991515e-16 | yes | differs: solver lower |
| rosenbrock_optima_100 | matlab fmincon sqp | 69.97 | 3.0791064e-13 | yes | differs: solver lower |
| rosenbrock_optima_100 | scipy BFGS | 291.9 | 3.9881872e-19 | yes | differs: solver lower |
| ball_constrained_10_optima | pluss | 1.161 | 8.5514332 | yes |  |
| ball_constrained_10_optima | matlab fmincon interior-point | 47.53 | 8.5514353 | yes | same |
| ball_constrained_10_optima | matlab fmincon sqp | 9.316 | 8.5514333 | yes | same |
| ball_constrained_10_optima | scipy SLSQP | 0.9788 | 8.5514333 | yes | same |
| garch11_40 | pluss InternalProtocol | 120.5 | 13.763176 | yes |  |
| garch11_40 | pluss SequentialQP | 226.5 | 13.763136 | yes |  |
| garch11_40 | matlab fmincon interior-point | 59.97 | 13.763138 | yes | same |
| garch11_40 | matlab fmincon sqp | 15.74 | 13.763136 | yes | same |
| garch11_200 | pluss InternalProtocol | 552.1 | 67.826185 | yes |  |
| garch11_200 | pluss SequentialQP | 565.9 | 67.826185 | yes |  |
| garch11_200 | matlab fmincon interior-point | 26.89 | 67.826185 | yes | same |
| garch11_200 | matlab fmincon sqp | 11.16 | 67.826185 | yes | same |
| garch11_800 | pluss InternalProtocol | 2364 | 342.30067 | yes |  |
| garch11_800 | pluss SequentialQP | 2485 | 342.30067 | yes |  |
| garch11_800 | matlab fmincon interior-point | 42.05 | 342.30067 | yes | same |
| garch11_800 | matlab fmincon sqp | 9.028 | 342.30067 | yes | same |
| qp_simplex_50_tight | pluss | 19.42 | -1.7675901 | yes |  |
| qp_simplex_200_tight | pluss | 411.8 | -3.6223931 | yes |  |

## Accuracy: where the answers differ

- **Simplex-constrained quadratic program.** At its default tolerances (1e-5) pluss's `qp::solve` returns an objective of -1.77159 (n = 50) and -3.6982 (n = 200); `quadprog`, SLSQP and the tight-tolerance pluss run agree on -1.76759 and -3.62239. The default answer is lower only because it violates the constraints (sum of x off by 5e-5, a variable at -8e-5 for n = 50). With tolerances of 1e-9 pluss matches MATLAB and takes 19 ms and 412 ms. So at default settings pluss's quadratic-program answers are correct to about three digits, not seven.
- **Rosenbrock, 100 variables, `optima`.** Stops unconverged at 100 iterations with an objective of 82.3; `fmincon` sqp and interior-point reach 3e-13 and 3e-16. At 10 variables `optima` reaches 1.8e-7 against 1.7e-13 (sqp) and 6e-16 (interior-point): converged, but several orders less tight than MATLAB at the same default tolerance.
- **`septima` L-BFGS** reaches 5e-20 (10 variables) and 1e-18 (100), tighter than `fminunc` (4e-10, 5e-11).
- **Roots.** pluss residuals are 1e-13 to 1e-16; `fsolve` stops near 1e-8 and `fzero` near 1e-9 to 1e-10 at the tolerances above.
- Linear programs, knapsacks, the box-constrained quadratic program, the ball-constrained problem and all three GARCH tiers agree with MATLAB to the printed digits.

## Speed

- **linprog interior point:** MATLAB is 3.3 times faster at 50 x 100 (11 ms against 37 ms); pluss is 1.8 times faster at 200 x 400 (124 ms against 220 ms) and 4.7 times faster at 500 x 1000 (735 ms against 3.4 s).
- **Simplex:** MATLAB's dual simplex is about the same at 50 x 100 and 18 times faster at 200 x 400, 130 times faster at 500 x 1000 (155 ms against 20 s).
- **Integer programs:** `intlinprog` takes 23 ms and 15 ms; pluss takes 3.3 s and 9.2 s (140 and 630 times slower).
- **Quadratic programs:** box, pluss is faster at n = 50 (1.6 ms against 2.7 ms) and 2.8 times slower at n = 200; simplex, `quadprog` is 4 times (n = 50) and 28 times (n = 200) faster than pluss at its default tolerance.
- **Roots:** batched `illinois` beats a `fzero` loop by 2.7 times for one lane and 1.9 times at 100 000 lanes (level at 1 000); pluss `newton` beats `fsolve` by 13 times, 4.4 times and 1.5 times at 1, 1 000 and 100 000 lanes.
- **Smooth minimisation:** `septima` is 4.9 times (n = 10) and 12 times (n = 100) slower than `fminunc`; `optima` is level with `fmincon` sqp at n = 10 (13 ms against 12 ms) and 4.2 times faster than interior-point.
- **Ball-constrained:** pluss 1.2 ms against 9.3 ms (sqp) and 48 ms (interior-point).
- **GARCH:** `fmincon` sqp finishes in 16, 11 and 9 ms for N = 40, 200 and 800; pluss's `SequentialQP` takes 227, 566 and 2 485 ms, so MATLAB is 14, 51 and 275 times faster. The pluss cost grows with the series length because the likelihood recurrence is recorded step by step on the tape.

## Older MATLAB-style reports

The three `OPTIMA_*` reports and `OPTIMIZER_BENCHMARKING.md` came from reference notes and scripts that are not in this repository.
Their GARCH(1,1) slice (N = 40, 200, 800) is re-measured above with a new MATLAB script on identical data. The structured and
pathology reports, the working-set benchmark, and the `septima` against `torch::optim::LBFGS` reproduction were **not** re-measured:
no script for them exists here. The repository's MATLAB accuracy scripts (`verification/constrained_parity/hs_parity.m`,
`random_qp_parity.m`, `verification/ngarch_fit/matlab_fit.m`) were not run for this report.

## Not measured

MATLAB's `ga`, `patternsearch` and `fminsearch` against the derivative-free solvers; `lsqnonlin`; sparse and NETLIB-scale linear
programs; warm starts; multi-start; and thread-count effects.
