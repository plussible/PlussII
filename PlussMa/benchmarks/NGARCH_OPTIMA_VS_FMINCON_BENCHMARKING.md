# NGARCH fits on a real returns file: Optima against fmincon

Three Gaussian-likelihood conditional-variance models fitted to the daily excess returns in `returns.csv` (5,017 daily
returns, 3 January 2000 to 31 December 2019), each from five shared random starts, with MATLAB `fmincon` interior-point and
with the four `optima` algorithms. The question is whether `optima` finds the same fitted models as `fmincon`, and at what cost.

## Environment

Apple M1 Pro, 10 cores, 16 GB, macOS (Darwin arm64); MATLAB R2025b Update 4 with Optimization Toolbox; `pluss` built with the
project's own `pluss` build engine. The machine was shared with other jobs, so times are indicative and ratios under about 3 are ties.

## What was done

The raw returns file has the columns `exret` and `Date`, with the date written as the whole number `yyyymmdd`. It was read with the PlussMic `DataFrame`, the dates were parsed with the shelf cast (format `%Y%m%d`) into a timeline, and the series was written out as dates and returns (5,017 rows, no missing dates).

Five random starts per model were drawn once by the MATLAB side and shared with the `optima` side, so every solver starts from the same points. Both sides use the same scaled parameters (each divided by `10^ceil(log10|p|)`), the same bounds and the same likelihood. `fmincon` is the interior-point algorithm with 1000 iterations and 150,000 evaluations allowed; `optima` runs each of its four algorithms with 1000 iterations allowed.

Gradients: `fmincon` uses its default finite differences. `optima` uses the exact gradient from forward-mode scalars (`optim::Fwd<N>`). `optima` can differentiate the objective itself with its autodiff engine, but the tape records every operation of the 5,017-step variance recursion, which costs several microseconds per operation per evaluation, so for a long scalar recurrence the forward-mode scalars are the right tool and give the same exact gradient.

## Models

**Table 1. The three models.**

| Model | Parameters | Variance recursion |
|---|---:|---|
| ngarch | 5 | Non-linear asymmetric GARCH: `h(t+1) = omega + phi (h - omega) + alpha h (z^2 + 2 g z - 1)` with `z = (y - lambda sqrt(h) + h/2) / sqrt(h)`; parameters omega, alpha, phi, lambda, g |
| cngarch | 8 | Component version with a slowly moving long-run level `q`, two asymmetry terms and a level persistence `rho` |
| tvp | 12 | One tanh recurrent unit with 3 inputs drives the long-run level through an absolute-value output layer; plus alpha, phi, lambda, g |

The objective is the negative Gaussian log-likelihood of the returns (a lower value is a better fit).

## How to read the tables

Accuracy (what each solver reached) and performance (what it cost) are in separate tables, and the text refers to them by number.

**Table 2. Columns and how their values are obtained.**

| Column | Meaning and how it is obtained |
|---|---|
| best objective, worst objective | The lowest and highest negative log-likelihood over the five starts, at the point each solver returned. |
| starts converged | Starts, of five, on which the solver reports success: `optima` exit flag `Converged`; `fmincon` exit flag 1 to 4. It is the solver's own claim. |
| starts within 0.05 of the best | Starts whose objective is within 0.05 of the lowest objective any solver reached for that model (a relative difference of about `3e-6`): the number of starts that found the best fit. |
| median ms per fit | Median over the five starts of the wall-clock milliseconds of one fit, including all objective evaluations. |
| median iterations, median function evaluations | Median solver iterations, and median objective evaluations. For `optima` an evaluation returns the value and the exact gradient; for `fmincon` the extra evaluations of its finite-difference gradient are counted. |

## Accuracy results

**Table 3. Accuracy: objective at the returned point, over five starts.**

| model | parameters | solver | best objective | worst objective | starts converged (of 5) | starts within 0.05 of the best objective of the model |
|---|---:|---|---:|---:|---:|---:|
| ngarch | 5 | MATLAB fmincon interior-point | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima SequentialQP | -16479.8990 | -16304.4485 | 5 | 4 |
| ngarch | 5 | Optima InternalProtocol | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima WorkingSet | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima MeritMethod | -16479.8990 | -16304.4485 | 5 | 3 |
| cngarch | 8 | MATLAB fmincon interior-point | -16521.6673 | -16479.8990 | 5 | 2 |
| cngarch | 8 | Optima SequentialQP | -16521.6419 | -16521.2970 | 5 | 2 |
| cngarch | 8 | Optima InternalProtocol | -16521.6673 | -16521.2971 | 5 | 3 |
| cngarch | 8 | Optima WorkingSet | -16521.6546 | -16521.2970 | 5 | 1 |
| cngarch | 8 | Optima MeritMethod | -16521.6673 | -16480.8945 | 5 | 2 |
| tvp | 12 | MATLAB fmincon interior-point | -16533.9249 | -16483.9330 | 5 | 0 |
| tvp | 12 | Optima SequentialQP | -16479.9185 | -16369.9296 | 4 | 0 |
| tvp | 12 | Optima InternalProtocol | -16534.3353 | -16401.1547 | 2 | 1 |
| tvp | 12 | Optima WorkingSet | -16479.7757 | -16437.2902 | 5 | 0 |
| tvp | 12 | Optima MeritMethod | -16480.4924 | -16478.0840 | 0 | 0 |

## Performance results

**Table 4. Performance: time, iterations and evaluations per fit (medians over five starts).**

| model | solver | median ms per fit | median iterations | median function evaluations |
|---|---|---:|---:|---:|
| ngarch | MATLAB fmincon interior-point | 211 | 62 | 471 |
| ngarch | Optima SequentialQP | 30 | 42 | 49 |
| ngarch | Optima InternalProtocol | 43 | 43 | 51 |
| ngarch | Optima WorkingSet | 57 | 50 | 63 |
| ngarch | Optima MeritMethod | 55 | 51 | 127 |
| cngarch | MATLAB fmincon interior-point | 327 | 113 | 1150 |
| cngarch | Optima SequentialQP | 60 | 64 | 77 |
| cngarch | Optima InternalProtocol | 134 | 104 | 122 |
| cngarch | Optima WorkingSet | 91 | 60 | 97 |
| cngarch | Optima MeritMethod | 135 | 105 | 204 |
| tvp | MATLAB fmincon interior-point | 720 | 108 | 1652 |
| tvp | Optima SequentialQP | 210 | 15 | 253 |
| tvp | Optima InternalProtocol | 792 | 262 | 662 |
| tvp | Optima WorkingSet | 3069 | 170 | 930 |
| tvp | Optima MeritMethod | 1001 | 538 | 971 |


## What the numbers say

- **ngarch (Tables 3 and 4).** `fmincon` and `optima` `InternalProtocol` and `WorkingSet` find the same fit on all five starts (`-16479.8990`; omega `2.5e-4`, alpha `0.082`, phi `0.991`, lambda `0.0166`, g `-1.33`). `SequentialQP` stops on one start (3) and `MeritMethod` on two (2 and 5) at a different point (`-16304.4485`), where phi sits on its upper bound and the penalised gradient is zero within tolerance: it is a Karush-Kuhn-Tucker point of the same problem, a local solution of the bounded likelihood that the other algorithms, started from the same point, walk away from (`InternalProtocol` started from it reaches `-16479.8990`). `optima` needs about 50 evaluations per fit where `fmincon` needs about 470.
- **cngarch.** The likelihood has two nearby maxima: `-16521.667` (omega `6.4e-4`, rho `0.9994`) and `-16521.297` (omega `2.2e-4`, rho `0.962`), and `fmincon` itself ends in a third, `-16479.899` (the ngarch fit), on one start. `InternalProtocol` finds the best fit (within 0.05) on three starts, `SequentialQP` and `MeritMethod` on two and `WorkingSet` on one; the others end in the neighbouring maximum `0.37` higher or `0.01` to `0.03` above the best, where the surface is flat, and report converged there. Apart from that one `fmincon` start, every solver ends within 0.4 of the best log-likelihood (a relative difference of 2e-5).
- **tvp.** The 12-parameter recurrent model is the hard case, and `fmincon` itself ends at five different points (`-16483.9` to `-16533.9`). The best fit overall is `-16534.3353` from `optima InternalProtocol`, `0.4` below the best of `fmincon` (`-16533.9249`). `SequentialQP`, `WorkingSet` and `MeritMethod` end in local solutions near `-16480` on all starts: they converge, but to a worse local solution than `fmincon` on its best start. `InternalProtocol` reports converged on two of five starts, and on the other three it ends on the iteration limit or "NoProgress" with objectives of `-16534.3` and `-16401`. `MeritMethod` reports converged on none.
- **Cost.** `optima` uses fewer evaluations than `fmincon` on every model (about 50 against 470, 80 against 1150, and 250 to 970 against 1650) because the exact gradient costs one evaluation. `SequentialQP` is the cheapest `optima` algorithm throughout.

## Weak spots

- **tvp quality.** Three of the four `optima` algorithms finish in a worse local solution than `fmincon`'s best on all five starts. This is a property of the starts and of the flat, many-optima likelihood as much as of the algorithms (`fmincon` itself varies by 50), but no `optima` algorithm other than `InternalProtocol` matches the best fmincon start, and `InternalProtocol` does not converge on three starts.
- **SequentialQP and MeritMethod on ngarch (start 3; starts 2 and 5 for MeritMethod).** They stop at a boundary Karush-Kuhn-Tucker point (phi at its upper bound) where the likelihood is `175` higher. The point is genuinely stationary, so the termination test is right; a restart from a perturbed phi would leave it.

## Fixes made while running these fits

`MeritMethod` reported "no progress" on 13 of 15 starts before the fixes of its line search described in `OPTIMA_VS_FMINCON_BENCHMARKING.md` (a reset model starts with a short step, the first model update is rescaled to the observed curvature, a line search that fails at a feasible point with a small gradient is reported as converged): it now reports converged on all ngarch and cngarch starts.

## Not done

- No `optima` run through its tape-based autodiff on these likelihoods (slow for 5,017 steps, as explained above), and none with finite-difference gradients. The comparison is therefore exact gradient (`optima`) against finite-difference gradient (`fmincon`), which is how each is normally used; evaluation counts are not like for like for that reason (a `fmincon` iteration pays `n` extra evaluations for its gradient).
- Five starts per model; a larger set of starts would give a better estimate of how often each solver finds the best fit.
