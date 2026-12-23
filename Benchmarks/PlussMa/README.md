# PlussMa benchmarks

- [Solvers against scipy.optimize](OPTIM_SCIPY_BENCHMARKING.md): linear, integer and quadratic programs, roots and smooth minimisation, timed with the objective each reached (2026-12-15). Programs: [`optim_bench.cpp`](../../PlussMa/benchmarks/optim_bench.cpp), [`optim_vs_scipy.py`](../../PlussMa/benchmarks/optim_vs_scipy.py).
- [Physics against numpy and scipy](NATSCI_PHYSICS_BENCHMARKING.md): ideal gas, NASA polynomials, orbital elements, Kepler, propagation and Lambert transfers, largest disagreement and time per call (2026-12-22). Programs: [`natsci_physics_bench.cpp`](../../PlussMa/benchmarks/natsci_physics_bench.cpp), [`natsci_physics_vs_numpy.py`](../../PlussMa/benchmarks/natsci_physics_vs_numpy.py).
- [Solvers against MATLAB](OPTIM_MATLAB_BENCHMARKING.md): the same problems with fmincon, fminunc, quadprog, linprog, intlinprog, fzero and fsolve, objectives side by side, and the GARCH slice (2026-12-15). Programs: [`optim_vs_matlab.m`](../../PlussMa/benchmarks/optim_vs_matlab.m), [`optim_vs_matlab.py`](../../PlussMa/benchmarks/optim_vs_matlab.py), [`garch_dump.cpp`](../../PlussMa/benchmarks/garch_dump.cpp).
- [DFO against MATLAB global solvers](DFO_VS_GLOBAL_BENCHMARKING.md): Nelder-Mead, pattern search, differential evolution and particle swarm against `fminsearch`, `patternsearch`, `ga` and `particleswarm` on six bounded test functions at 20000 evaluations (2026-12-21). Programs: [`dfo_vs_global_bench.cpp`](../../PlussMa/benchmarks/dfo_vs_global_bench.cpp), [`dfo_vs_global.m`](../../PlussMa/benchmarks/dfo_vs_global.m).
- [Septima against Minimax and MATLAB](SEPTIMA_BENCHMARKING.md): Rosenbrock to 1000 variables, constrained least squares on the simplex, and a step into a region where the objective is NaN (2026-12-21). Programs: [`septima_vs_minimax_bench.cpp`](../../PlussMa/benchmarks/septima_vs_minimax_bench.cpp), [`septima_vs_fmincon.m`](../../PlussMa/benchmarks/septima_vs_fmincon.m).
- [Optima against MATLAB fmincon](OPTIMA_VS_FMINCON_BENCHMARKING.md): Hock-Schittkowski programs, 120 random quadratic programs, GARCH(1,1) and stochastic-volatility likelihoods (Kalman and particle filter), with the objective reached beside time and iterations (2026-12-21). Programs: [`optima_vs_fmincon_bench.cpp`](../../PlussMa/benchmarks/optima_vs_fmincon_bench.cpp), [`optima_vs_fmincon.m`](../../PlussMa/benchmarks/optima_vs_fmincon.m).
- [Scanning from many starting points](OPTIM_SCAN_BENCHMARKING.md): `optim::scan` serial against parallel on a taped likelihood, and a run-by-run check that both give the same numbers (2026-12-22).
- [Optimizer benchmarking and findings](OPTIMIZER_BENCHMARKING.md)
- [Optima clone parity](OPTIMA_CLONE_PARITY_BENCHMARKING.md)
- [Optima structured clone parity](OPTIMA_STRUCTURED_CLONE_PARITY_BENCHMARKING.md)
- [Optima pathology clone parity](OPTIMA_PATHOLOGY_CLONE_PARITY_BENCHMARKING.md)

The reports below the first entry are historical, written against MATLAB-style baselines; only the GARCH slice has been re-measured against MATLAB (R2025b); see the MATLAB report above for what was not.

These are historical measured reports. Rerun the workloads before treating a result as current.
