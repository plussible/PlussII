# Optima Pathology Clone-Parity Benchmarks

Purpose: record live `optima(...)` runs that intentionally trigger pathological exits, so stall diagnostics are justified by real solver behavior instead of synthetic state injection alone.

Benchmark executable:
- `plussma_optima_pathology_clone_parity_bench`

Reproduction inputs: local optimization reference notes, which are not distributed with this repository.

## Results

Measured 2026-12-29, source revision `b719aa5f3` with the fix to the program's scalar helper (it read a one-element array with a call that no longer accepts one), `-O3 -march=native`, on a node of the research cluster described in [OPTIM_SCIPY_BENCHMARKING.md](OPTIM_SCIPY_BENCHMARKING.md) (four cores of it, shared). The table has no time column.

**Table 1. Accuracy: exit and stall category of each pathological case.**

| Case | Solver | Exit | Stall | EvalStatus | Iter | Eval | Objective | Violation | First-order | Complementarity | Step |
|---|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|
| NonFiniteInitial | SequentialQP | NonFiniteEvaluation | nonfinite-callback-region | 1 | 0 | 1 | nan | 0 | inf | 0 | 0 |
| NonFiniteInitial | InternalProtocol | NonFiniteEvaluation | nonfinite-callback-region | 1 | 0 | 16 | nan | 0 | inf | inf | 0 |
| BoundaryLimited | SequentialQP | Converged | none | 0 | 0 | 1 | 1 | 0 | 2e-08 | 0 | 0 |
| SearchDirectionCollapse | SequentialQP | NoProgress | search-direction-collapse | 0 | 0 | 1 | 1 | 0 | 2 | 0 | 0 |
| RecoveryFailure | SequentialQP | NoProgress | recovery-failure | 0 | 0 | 1 | 0.5625 | 0.8 | 1.5 | 0 | 0 |
| FeasibilityFailure | InternalProtocol | NoProgress | feasibility-failure | 0 | 0 | 2 | 0 | 0.9 | 0.99 | 0.01 | 0 |
| ComplementarityProbe | InternalProtocol | MaxIterations | complementarity-stagnation | 0 | 1 | 3 | 1.28412 | 0 | 0.4004 | 0.0408147 | 0.871178 |

## Assessment

- the stall taxonomy is backed by live solver runs for:
  - non-finite callback regions
  - search-direction collapse
  - SQP recovery failure
  - internal-protocol feasibility failure
  - internal-protocol complementarity stagnation
- `BoundaryLimited` no longer reaches its stall: `SequentialQP` now converges on that problem (first-order measure 2e-8, no iteration needed), so the boundary-limited category has no live case in this suite until a problem that still stalls on a boundary is found.
