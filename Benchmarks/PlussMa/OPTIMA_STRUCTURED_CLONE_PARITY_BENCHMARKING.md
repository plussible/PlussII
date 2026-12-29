# Optima Structured Clone-Parity Benchmarks

Purpose: record a larger structured benchmark family for `optima(...)` clone-parity work, beyond the standing GARCH slice.

Benchmark executable:
- `plussma_optima_structured_clone_parity_bench`

Family:
- `BandedProfile`

Structure:
- scalar parameter blocks `x_0 ... x_{n-1}`
- banded linear equality and inequality constraints
- box bounds
- smooth chain-coupled autodiff objective
- infeasible alternating start

Why this family matters:
- it is larger than the current GARCH standing slice
- it already exposes the difference between “finds a feasible point fast” and “solves the structured problem well”
- it is the right baseline family for the upcoming sparse-routing work

## Results

Environment: the node of [OPTIM_SCIPY_BENCHMARKING.md](OPTIM_SCIPY_BENCHMARKING.md), the same job (2026-12-29, source revision `b719aa5f3`, `-O3 -march=native`, an exclusive 52-core node, no other load).

**Table 1. Accuracy: the banded family, with the time of each run.**

| Family | n | Solver | Exit | Stall | Iter | Eval | Objective | Constr viol | First-order | Complementarity | Max \|x-target\| | Time ms | Best feasible |
|---|---:|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| BandedProfile | 16 | SequentialQP | Converged | none | 15 | 18 | 0.002774 | 0.000000 | 0.000029 | 0.000000 | 0.005957 | 68.910065 | yes |
| BandedProfile | 16 | InternalProtocol | Converged | none | 10 | 18 | 0.002774 | 0.000000 | 0.000001 | 0.000000 | 0.005961 | 62.896267 | yes |
| BandedProfile | 32 | SequentialQP | Converged | none | 15 | 22 | 0.001356 | 0.000000 | 0.000009 | 0.000000 | 0.002895 | 128.094883 | yes |
| BandedProfile | 32 | InternalProtocol | Converged | none | 10 | 19 | 0.001356 | 0.000000 | 0.000000 | 0.000000 | 0.002891 | 115.002912 | yes |
| BandedProfile | 64 | SequentialQP | Converged | none | 16 | 17 | 0.000670 | 0.000000 | 0.000027 | 0.000000 | 0.001421 | 244.048228 | yes |
| BandedProfile | 64 | InternalProtocol | Converged | none | 9 | 19 | 0.000670 | 0.000000 | 0.000005 | 0.000000 | 0.001430 | 217.108982 | yes |

## Assessment

- both algorithms converge on all three sizes (n = 16, 32 and 64) and reach the same objective to the printed digits.
- `SequentialQP` takes 15 or 16 iterations at every size; its time grows from 69 ms to 244 ms with n.
- `InternalProtocol` takes 9 or 10 iterations and 18 or 19 evaluations at every size and is slightly faster than `SequentialQP` at each (63, 115 and 217 ms). An earlier measurement of this family needed 126 and 352 iterations (3.5 s and 24.9 s) at n = 16 and 32; the line-search changes listed under "Fixes made" in [OPTIMA_VS_FMINCON_BENCHMARKING.md](OPTIMA_VS_FMINCON_BENCHMARKING.md) account for the difference.
- the stall diagnostics report the exits as feasible-point tolerance exits, not iteration-limit stalls, complementarity stalls or boundary stalls.

## Open Gaps Exposed By This Family

- This family is the right benchmark to use while implementing sparse routing and stall taxonomy.
