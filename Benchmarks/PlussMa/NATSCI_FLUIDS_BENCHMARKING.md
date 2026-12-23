# Fluids and spectral solvers against numpy and an exact solution

The spectral transform and Poisson solve of `pluss::subsp::natsci::common`, the incompressible flow solver, the compressible gas solver and the reacting-flow chemistry step of `pluss::subsp::natsci::physics::fluids`,
each checked against an independent computation (numpy FFT, the exact Taylor-Green decay, the exact Riemann solution of the Sod tube, a closed-form rate law with an energy balance), with the largest disagreement and the time of one call. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-23 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1; CPU only |
| Python side | `cpp_env` python 3.12.9: numpy 2.4.3, scipy 1.17.1 |
| Load | Load average 2.3 to 3.3 on the 10 cores during the runs (background work of other sessions, no benchmark or build running beside). Treat ratios within a factor of two of 1 as ties. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
env -u PLUSS_DEPS python3 PlussMa/benchmarks/natsci_fluids_vs_numpy.py
```

The driver builds and runs `natsci_fluids_bench.cpp` with `pluss`, which writes its inputs, results and timings to a work
folder (`--work`, default `/tmp/natsci_fluids`); the Python side recomputes every result from the same inputs and prints the
two tables below. Times are medians in milliseconds of 5 calls after one warm-up call (3 for the time-stepping runs, 5 for numpy). Random inputs use a fixed seed (20261223).

Cases:
- `spectral::forward` and `spectral::solve` on a random 512 x 512 periodic plane; the references are `numpy.fft.rfft2` and a numpy division by the symbol of the five-point Laplacian. The solve is also checked by applying the Laplacian to a field and solving back.
- The Taylor-Green vortex on 64 x 64 points (viscosity 0.1, 100 steps of 0.01); the reference is the exact decay of the kinetic energy, 0.25 exp(-4 nu t), and of the velocity field.
- The Sod shock tube to t = 0.2 on 400 and 800 cells with the HLLC flux and the MC limiter; the reference is the exact Riemann solution, computed in Python.
- One chemistry step of 4 ms in 1e4 cells (fuel and oxidizer to product, second-order rate law, the mass fractions varying across the cells); the references are the closed form c0 / (1 + k c0 t) and an energy balance at constant internal energy, at the default tolerance (1e-6) and at 1e-10.

## Results

**Table 1. Accuracy: fluids and spectral routines against independent computations**

| Case | Reference | Measure | Value |
|---|---|---|---|
| spectral::forward, 512 x 512 | numpy.fft.rfft2 | max abs(difference) / max abs(spectrum) | 4.567e-16 |
| spectral::solve, 512 x 512, compact Laplacian | numpy FFT division by the symbol of the five-point Laplacian | max abs(difference) / max abs(solution) | 3.470e-13 |
| spectral::solve of the compact Laplacian of a field, 512 x 512 | the field without its mean | max difference | 5.917e-14 |
| Taylor-Green vortex, 64 x 64, nu = 0.1, 100 steps | exact kinetic energy 0.25 exp(-4 nu t) | max relative difference over the run | 3.212e-04 |
| Taylor-Green vortex at t = 1 | exact field exp(-2 nu t)(-cos x sin y, sin x cos y) | max velocity difference | 1.312e-04 |
| Sod shock tube at t = 0.2, 400 cells, HLLC with the MC limiter | exact Riemann solution | L1 error of the density | 1.774e-03 |
| Sod shock tube at t = 0.2, 400 cells, HLLC with the MC limiter | exact Riemann solution | L1 error of the velocity | 2.988e-03 |
| Sod shock tube at t = 0.2, 400 cells, HLLC with the MC limiter | exact Riemann solution | L1 error of the pressure | 1.254e-03 |
| Sod shock tube at t = 0.2, 400 cells | the closed tube | total mass change | 0.000e+00 |
| Sod shock tube at t = 0.2, 800 cells, HLLC with the MC limiter | exact Riemann solution | L1 error of the density | 9.821e-04 |
| Sod shock tube at t = 0.2, 800 cells, HLLC with the MC limiter | exact Riemann solution | L1 error of the velocity | 1.623e-03 |
| Sod shock tube at t = 0.2, 800 cells, HLLC with the MC limiter | exact Riemann solution | L1 error of the pressure | 6.482e-04 |
| Sod shock tube at t = 0.2, 800 cells | the closed tube | total mass change | 0.000e+00 |
| Sod shock tube, cell size halved from 400 to 800 cells | L1 error of 400 cells over L1 error of 800 cells | ratio for the density | 1.806e+00 |
| Sod shock tube, cell size halved from 400 to 800 cells | L1 error of 400 cells over L1 error of 800 cells | ratio for the velocity | 1.842e+00 |
| Sod shock tube, cell size halved from 400 to 800 cells | L1 error of 400 cells over L1 error of 800 cells | ratio for the pressure | 1.935e+00 |
| reacting::react, 1e4 cells, F + O -> P, 4 ms | closed form c0 / (1 + k c0 t) | max abs(partial density difference) / rho | 4.677e-06 |
| reacting::react, 1e4 cells, F + O -> P, 4 ms | energy balance at constant energy | max temperature difference (K) | 1.132e-02 |
| reacting::react, rtol 1e-10, 1e4 cells, 4 ms | closed form c0 / (1 + k c0 t) | max abs(partial density difference) / rho | 1.029e-08 |
| reacting::react, rtol 1e-10, 1e4 cells, 4 ms | energy balance at constant energy | max temperature difference (K) | 2.491e-05 |

**Table 2. Performance: median time of one call, milliseconds**

| Case | Reference | Reference (ms) | pluss (ms) | Ratio (reference / pluss) |
|---|---|---|---|---|
| spectral::forward, 512 x 512 | numpy.fft.rfft2 | 0.89 | 0.77 | 1.16 |
| spectral::solve, 512 x 512 | numpy rfft2, division, irfft2 | 2.29 | 5.60 | 0.41 |
| Taylor-Green vortex, 64 x 64, 100 steps | none (no comparable routine in numpy) | - | 119.39 | - |
| Sod shock tube, 400 cells to t = 0.2 (434 steps) | none (the exact solution is a formula, not a time-stepping solver) | - | 682.67 | - |
| Sod shock tube, 800 cells to t = 0.2 (868 steps) | none (as above) | - | 1576.40 | - |
| reacting::react, 1e4 cells, 4 ms (57 steps) | none (the closed form is not an integrator) | - | 5268.50 | - |

Table 1 shows the transform and the solve agreeing with numpy to rounding. The time-stepping solvers differ from the exact solutions by what their discretisation predicts, which is by design: the Taylor-Green energy by 3.2e-4 relative at 64 x 64 points; the Sod tube by L1 errors of 1.8e-3 (density), 3.0e-3 (velocity) and 1.3e-3 (pressure) at 400 cells, falling by factors of 1.8 to 1.9 when the cells are halved, as a shock-capturing scheme does on a profile with a shock, a contact and a rarefaction; total mass in the closed tube is unchanged. The reacting step differs from the closed form by 4.7e-6 (of the density) and 1.1e-2 K at the default tolerance of 1e-6, and by 1.0e-8 and 2.5e-5 K at 1e-10, so the difference follows the tolerance that the caller sets.

Where pluss is slower than the reference, plainly:

- **`spectral::solve`** (0.41 of numpy). Each call builds the eigenvalue symbol of the Laplacian from sines on the grid, and then does a divide and a multiply over the complex spectrum, each a separate Series operation on 131 thousand complex numbers; numpy builds the symbol once outside the timed call in this driver and divides in place. The transform alone (`spectral::forward`) is level with numpy (1.2).
- **Time-stepping runs** have no numpy counterpart (the references are exact formulas), so Table 2 lists no ratio. The Sod tube takes 434 steps in 686 ms for 400 cells (1.6 ms a step) and 868 steps in 1581 ms for 800 cells; the step cost grows far less than the cell count, so on a grid this small the run is limited by the per-operation cost of Series (a step is dozens of operations on arrays of a few hundred numbers), not by the arithmetic. The reacting step takes 57 steps in 5.3 s for 1e4 cells (about 92 ms a step), each step evaluating the mechanism's rates and the thermodynamics of every cell and solving the implicit stage; we have not profiled the split further.

Raw data: [`natsci_fluids_results.txt`](../../PlussMa/benchmarks/natsci_fluids_results.txt).
