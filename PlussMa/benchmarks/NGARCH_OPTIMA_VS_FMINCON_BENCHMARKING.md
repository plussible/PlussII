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

Gradients. The like-for-like comparison gives both sides the same kind of gradient: forward finite differences on the scaled parameters with step `sqrt(eps) * max(|theta|, 1)`, which is the `fmincon` default, computed by the `optima` side from the same likelihood. Tables 3 and 5 are that comparison. A second set of runs gives `optima` the exact gradient from forward-mode scalars (`optim::Fwd<N>`; `optima` can also differentiate the objective with its autodiff engine, but the tape records every operation of the 5,017-step variance recursion and is far too slow here). Tables 4 and 6 are those runs set beside the same `fmincon` rows: each solver with the gradient it has of its own, which is how each is used in practice (`fmincon` has no automatic differentiation; it differences numerically). That is a comparison of the two products, not of the two algorithms, and the `fmincon` rows in Tables 3 to 6 are the same runs. Evaluation counts for the finite-difference runs count every evaluation of the likelihood, that is `n + 1` for each gradient, as `fmincon` counts its `funcCount`.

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
| median iterations, median function evaluations | Median solver iterations, and median objective evaluations. In Tables 3 and 5 every evaluation of the likelihood is counted, including those of the finite-difference gradient, on both sides. In Tables 4 and 6 an `optima` evaluation returns the value and the exact gradient together and counts once. |

## Accuracy results

**Table 3. Accuracy, same finite-difference gradient on both sides: objective at the returned point, over five starts.**

| model | parameters | solver | best objective | worst objective | starts converged (of 5) | starts within 0.05 of the best objective of the model |
|---|---:|---|---:|---:|---:|---:|
| ngarch | 5 | MATLAB fmincon interior-point (finite differences) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima SequentialQP (finite differences) | -16479.8990 | -16304.4485 | 5 | 3 |
| ngarch | 5 | Optima InternalProtocol (finite differences) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima WorkingSet (finite differences) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima MeritMethod (finite differences) | -16479.8990 | -16304.4485 | 3 | 3 |
| cngarch | 8 | MATLAB fmincon interior-point (finite differences) | -16521.6673 | -16479.8990 | 5 | 2 |
| cngarch | 8 | Optima SequentialQP (finite differences) | -16521.6440 | -16521.2970 | 5 | 2 |
| cngarch | 8 | Optima InternalProtocol (finite differences) | -16521.6673 | -16521.2971 | 5 | 3 |
| cngarch | 8 | Optima WorkingSet (finite differences) | -16521.6533 | -16521.2970 | 5 | 1 |
| cngarch | 8 | Optima MeritMethod (finite differences) | -16521.6572 | -16480.8945 | 1 | 2 |
| tvp | 12 | MATLAB fmincon interior-point (finite differences) | -16533.9249 | -16483.9330 | 5 | 0 |
| tvp | 12 | Optima SequentialQP (finite differences) | -16479.8701 | -16370.2805 | 4 | 0 |
| tvp | 12 | Optima InternalProtocol (finite differences) | -16508.1973 | -16414.3135 | 2 | 0 |
| tvp | 12 | Optima WorkingSet (finite differences) | -16476.6309 | -16424.1787 | 5 | 0 |
| tvp | 12 | Optima MeritMethod (finite differences) | -16478.0889 | -16396.1799 | 0 | 0 |

**Table 4. Accuracy, each solver with its own gradient (`fmincon` finite differences, `optima` exact): objective at the returned point, over five starts.**

| model | parameters | solver | best objective | worst objective | starts converged (of 5) | starts within 0.05 of the best objective of the model |
|---|---:|---|---:|---:|---:|---:|
| ngarch | 5 | MATLAB fmincon interior-point (finite differences) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima SequentialQP (exact gradient) | -16479.8990 | -16304.4485 | 5 | 4 |
| ngarch | 5 | Optima InternalProtocol (exact gradient) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima WorkingSet (exact gradient) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima MeritMethod (exact gradient) | -16479.8990 | -16304.4485 | 5 | 3 |
| cngarch | 8 | MATLAB fmincon interior-point (finite differences) | -16521.6673 | -16479.8990 | 5 | 2 |
| cngarch | 8 | Optima SequentialQP (exact gradient) | -16521.6419 | -16521.2970 | 5 | 2 |
| cngarch | 8 | Optima InternalProtocol (exact gradient) | -16521.6673 | -16521.2971 | 5 | 3 |
| cngarch | 8 | Optima WorkingSet (exact gradient) | -16521.6546 | -16521.2970 | 5 | 1 |
| cngarch | 8 | Optima MeritMethod (exact gradient) | -16521.6673 | -16480.8945 | 5 | 2 |
| tvp | 12 | MATLAB fmincon interior-point (finite differences) | -16533.9249 | -16483.9330 | 5 | 0 |
| tvp | 12 | Optima SequentialQP (exact gradient) | -16479.9185 | -16369.9296 | 4 | 0 |
| tvp | 12 | Optima InternalProtocol (exact gradient) | -16534.3353 | -16401.1547 | 2 | 1 |
| tvp | 12 | Optima WorkingSet (exact gradient) | -16479.7757 | -16437.2902 | 5 | 0 |
| tvp | 12 | Optima MeritMethod (exact gradient) | -16480.4924 | -16478.0840 | 0 | 0 |

## Performance results

**Table 5. Performance, same finite-difference gradient on both sides: time, iterations and evaluations per fit (medians over five starts).**

| model | solver | median ms per fit | median iterations | median objective evaluations |
|---|---|---:|---:|---:|
| ngarch | MATLAB fmincon interior-point (finite differences) | 211 | 62 | 471 |
| ngarch | Optima SequentialQP (finite differences) | 77 | 36 | 378 |
| ngarch | Optima InternalProtocol (finite differences) | 78 | 44 | 306 |
| ngarch | Optima WorkingSet (finite differences) | 121 | 49 | 402 |
| ngarch | Optima MeritMethod (finite differences) | 195 | 72 | 1074 |
| cngarch | MATLAB fmincon interior-point (finite differences) | 327 | 113 | 1150 |
| cngarch | Optima SequentialQP (finite differences) | 234 | 69 | 1179 |
| cngarch | Optima InternalProtocol (finite differences) | 273 | 96 | 1080 |
| cngarch | Optima WorkingSet (finite differences) | 258 | 56 | 945 |
| cngarch | Optima MeritMethod (finite differences) | 459 | 113 | 1953 |
| tvp | MATLAB fmincon interior-point (finite differences) | 720 | 108 | 1652 |
| tvp | Optima SequentialQP (finite differences) | 2011 | 18 | 3081 |
| tvp | Optima InternalProtocol (finite differences) | 3010 | 271 | 5382 |
| tvp | Optima WorkingSet (finite differences) | 15040 | 170 | 11986 |
| tvp | Optima MeritMethod (finite differences) | 759 | 66 | 2132 |

**Table 6. Performance, each solver with its own gradient (`fmincon` finite differences, `optima` exact): time, iterations and evaluations per fit (medians over five starts).**

| model | solver | median ms per fit | median iterations | median objective evaluations |
|---|---|---:|---:|---:|
| ngarch | MATLAB fmincon interior-point (finite differences) | 211 | 62 | 471 |
| ngarch | Optima SequentialQP (exact gradient) | 30 | 42 | 49 |
| ngarch | Optima InternalProtocol (exact gradient) | 43 | 43 | 51 |
| ngarch | Optima WorkingSet (exact gradient) | 57 | 50 | 63 |
| ngarch | Optima MeritMethod (exact gradient) | 55 | 51 | 127 |
| cngarch | MATLAB fmincon interior-point (finite differences) | 327 | 113 | 1150 |
| cngarch | Optima SequentialQP (exact gradient) | 60 | 64 | 77 |
| cngarch | Optima InternalProtocol (exact gradient) | 134 | 104 | 122 |
| cngarch | Optima WorkingSet (exact gradient) | 91 | 60 | 97 |
| cngarch | Optima MeritMethod (exact gradient) | 135 | 105 | 204 |
| tvp | MATLAB fmincon interior-point (finite differences) | 720 | 108 | 1652 |
| tvp | Optima SequentialQP (exact gradient) | 210 | 15 | 253 |
| tvp | Optima InternalProtocol (exact gradient) | 792 | 262 | 662 |
| tvp | Optima WorkingSet (exact gradient) | 3069 | 170 | 930 |
| tvp | Optima MeritMethod (exact gradient) | 1001 | 538 | 971 |

## What the numbers say

- **Like for like (Tables 3 and 5).** With the same gradient, `optima` does not use fewer evaluations than `fmincon`. On `ngarch` `SequentialQP` and `InternalProtocol` use `378` and `306` evaluations against `471`, and on `cngarch` about `1100` against `1150`: level, within what the starts change. On `tvp` they use `3081` and `5382` against `1652`, and `WorkingSet` `11986`: `fmincon` is cheaper there. The evaluation advantage seen in Tables 4 and 6 comes from the exact gradient, which costs `optima` one evaluation where a finite-difference gradient costs `n + 1`.
- **ngarch.** `fmincon`, `InternalProtocol` and `WorkingSet` find the same fit on all five starts (`-16479.8990`; omega `2.5e-4`, alpha `0.082`, phi `0.991`, lambda `0.0166`, g `-1.33`). `SequentialQP` stops on one start (3) and `MeritMethod` on two at a different point (`-16304.4485`), where phi sits on its upper bound and the penalised gradient is zero within tolerance: a Karush-Kuhn-Tucker point of the same bounded problem (`InternalProtocol` started from it walks away to `-16479.8990`).
- **cngarch.** The likelihood has two nearby maxima, `-16521.667` (omega `6.4e-4`, rho `0.9994`) and `-16521.297` (omega `2.2e-4`, rho `0.962`), and `fmincon` ends in a third, `-16479.899` (the `ngarch` fit), on one start. `InternalProtocol` finds the best fit (within 0.05) on three starts, `SequentialQP` and `MeritMethod` on two and `WorkingSet` on one; the others end in the neighbouring maximum or `0.01` to `0.03` above the best, where the surface is flat. Apart from that one `fmincon` start every solver ends within 0.4 of the best log-likelihood (a relative difference of 2e-5).
- **tvp: `fmincon` is better here.** The 12-parameter recurrent model has many local solutions (`fmincon` itself ends at five different points, `-16483.9` to `-16533.9`). With the finite-difference gradient the best `optima` result is `-16508.20` (`InternalProtocol`), `26` below the best of `fmincon` (`-16533.92`), and no `optima` algorithm reaches within 0.05 of it on any start. `InternalProtocol` reports converged on two starts, `SequentialQP` on four, `WorkingSet` on five (at `-16476` to `-16424`) and `MeritMethod` on none.
- **Each solver with its own gradient (Tables 4 and 6).** Against `fmincon` with finite differences, `optima` with the exact gradient uses `49` to `127` evaluations on `ngarch`, `77` to `204` on `cngarch` and `253` to `971` on `tvp`, and `InternalProtocol` reaches `-16534.34` on `tvp`, `0.4` below the best of `fmincon`. That says the quality on `tvp` depends strongly on the gradient: the finite-difference noise on a 12-parameter recurrence is what costs `optima` the `26` above, and exact derivatives are the way to use `optima`; `fmincon` could be given a hand-derived gradient too (this was not done), and that comparison would then change.

## Weak spots

- **tvp with finite-difference gradients.** All four `optima` algorithms finish `26` or more above `fmincon`'s best, and `InternalProtocol` and `WorkingSet` use several times its evaluations.
- **MeritMethod with finite differences.** It reports converged on only 3 of 5 `ngarch` starts and 1 of 5 `cngarch` starts, and on `ngarch` start 2 it used `14104` evaluations (about `15` seconds) before stopping without convergence.
- **SequentialQP and MeritMethod on ngarch (start 3; starts 2 and 5 for MeritMethod with the exact gradient).** They stop at a boundary Karush-Kuhn-Tucker point (phi at its upper bound) where the likelihood is `175` higher. The point is genuinely stationary, so the termination test is right; a restart from a perturbed phi would leave it.

## Fixes made while running these fits

`MeritMethod` reported "no progress" on 13 of 15 starts with the exact gradient before the fixes of its line search described in `OPTIMA_VS_FMINCON_BENCHMARKING.md` (a reset model starts with a short step, the first model update is rescaled to the observed curvature, a line search that fails at a feasible point with a small gradient is reported as converged): it now reports converged on all `ngarch` and `cngarch` starts with the exact gradient.

## Not done

- `fmincon` was not given an exact gradient: it has no automatic differentiation, and a gradient of each recurrence would have to be derived by hand for each model. There is therefore no exact-gradient comparison between the two.
- No `optima` run through its tape-based autodiff on these likelihoods; it is too slow for 5,017 recurrence steps.
- `fmincon` keeps its iterates inside the bounds when it differences; the `optima` finite differences step forward without that adjustment.
- Five starts per model; a larger set would give a better estimate of how often each solver finds the best fit.
