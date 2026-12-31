# Optima Clone-Parity Benchmarks

> Note: the Linux timings in this report were taken before Linux has its own vector paths for elementwise Series operations, so they reflect the plain-loop fallback and will be remeasured after that work lands.

Purpose: record reproducible benchmark evidence for `optima(...)` clone-parity work, starting with a standing GARCH(1,1) benchmark slice and growing toward larger structured workloads.

Reproduction inputs: local optimization reference notes and demos under
`PlussMa/examples/Numerical/optimization`. The local reference notes are not distributed with this repository.

## GARCH(1,1) Standing Slice

Benchmark executable:
- `plussma_optima_clone_parity_bench`

Configuration:
- simulated observations: `40`
- truth:
  - `omega = 0.02`
  - `alpha = 0.08`
  - `beta = 0.90`
  - persistence `= 0.98`
- same likelihood surface for:
  - `SequentialQP`
  - `InternalProtocol`
  - `NelderMead`
  - `DE_PRMM`

Why this is the standing slice:
- it completes quickly enough to be a routine clone-parity benchmark
- the larger tiers (N = 200 and N = 800) now also run in under two seconds each for `optima` (Table 2); the DFO baselines are run on the N = 40 slice only
- `SequentialQP` and `InternalProtocol` are both evaluated here with MATLAB-scale iteration budgets rather than the undersized caps used early in the parity phase

### Results

Environment: [OPTIM_SCIPY_BENCHMARKING.md](OPTIM_SCIPY_BENCHMARKING.md) describes the node; this run is the same job (2026-12-29, source revision `b719aa5f3`, `-O3 -march=native`, an exclusive 52-core node, no other load). The simulated returns come from `std::normal_distribution`, which differs between macOS and Linux, so the figures differ from the macOS runs of earlier reports.

**Table 1. Accuracy: the standing GARCH slice (N = 40), with the time of each run.**

| Solver | Family | Exit | Stall | Iter | Eval | Objective | Constr viol | First-order | Complementarity | Best feasible | Best feas viol | Time ms | Persistence | \|omega err\| | \|alpha err\| | \|beta err\| |
|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| SequentialQP | Optima | Converged | none | 43 | 47 | 13.763136 | 0.000000 | 0.000003 | 0.000000 | 13.763136 | 0.000000 | 169.926777 | 0.982285 | 0.007031 | 0.080000 | 0.082285 |
| InternalProtocol | Optima | Converged | none | 16 | 22 | 13.763176 | 0.000000 | 0.000006 | 0.000000 | 13.763176 | 0.000000 | 83.233820 | 0.969681 | 0.002197 | 0.079997 | 0.069678 |
| NelderMead | DFO | Converged |  | 465 | 859 | 13.763136 | 0.000000 | 0.000000 | 0.000000 | nan | nan | 376.918522 | 0.430535 | 0.396904 | 0.080000 | 0.469465 |
| DE_PRMM | DFO | Converged |  | 25 | 1008 | 13.763136 | 0.000000 | 0.000000 | 0.000000 | nan | nan | 460.414716 | 0.714454 | 0.189050 | 0.080000 | 0.185546 |

**Table 2. Accuracy: the larger GARCH tiers (N = 200 and N = 800), `optima` only, with the time of each run.**

| N | Solver | Family | Exit | Stall | Iter | Eval | Objective | Constr viol | First-order | Complementarity | Best feasible | Best feas viol | Time ms | Persistence | \|omega err\| | \|alpha err\| | \|beta err\| |
|---:|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | SequentialQP | Optima | Converged | none | 20 | 24 | 67.826185 | 0.000000 | 0.000058 | 0.000000 | 67.826185 | 0.000000 | 412.104201 | 0.991704 | 0.013421 | 0.002955 | 0.008748 |
| 200 | InternalProtocol | Optima | Converged | none | 15 | 25 | 67.826185 | 0.000000 | 0.000005 | 0.000000 | 67.826185 | 0.000000 | 424.250945 | 0.991704 | 0.013421 | 0.002954 | 0.008750 |
| 800 | SequentialQP | Optima | Converged | none | 21 | 22 | 342.300668 | 0.000000 | 0.000001 | 0.000000 | 342.300668 | 0.000000 | 1736.035780 | 0.994205 | 0.012786 | 0.034066 | 0.048271 |
| 800 | InternalProtocol | Optima | Converged | none | 20 | 22 | 342.300668 | 0.000000 | 0.000005 | 0.000000 | 342.300668 | 0.000000 | 1730.566074 | 0.994206 | 0.012787 | 0.034067 | 0.048272 |

### Assessment

- both `optima(...)` backends now converge cleanly on the standing GARCH slice
- the SQP parity gap on this slice was closed by adding a mature feasible-point stop based on tiny predicted improvement, in the same spirit as `fmincon`’s `TolFunValue` logic
- Both `optima(...)` backends materially outperform the DFO baselines in parameter recovery on this benchmark slice.
- The DFO baselines match the objective value closely, but land on much worse parameter estimates, which suggests this likelihood surface is not strongly identifying parameters at this sample size.

### Open Gaps

- The time of the larger tiers grows with the series length (0.17 s at N = 40 to 1.7 s at N = 800 for `SequentialQP`) because the likelihood recurrence is recorded step by step on the tape; the forward-mode form of the same objective is timed in [OPTIMA_VS_FMINCON_BENCHMARKING.md](OPTIMA_VS_FMINCON_BENCHMARKING.md).
- The benchmark table currently covers only the first real workload family; larger structured problems are in [OPTIMA_STRUCTURED_CLONE_PARITY_BENCHMARKING.md](OPTIMA_STRUCTURED_CLONE_PARITY_BENCHMARKING.md).
