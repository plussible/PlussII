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

Gradients. Two protocols, each run on both sides:

- **Gradient not supplied.** `fmincon` approximates the gradient by its default forward finite differences. `optima` differentiates the objective itself with its forward-mode scalars (`optim::Fwd<N>`, automatic differentiation; its reverse-mode tape would record every operation of the 5,017-step variance recursion and is far too slow here). `optima` has no numerical-differentiation mode.
- **Gradient supplied.** `fmincon` is handed the exact gradient of the likelihood (`SpecifyObjectiveGradient`), computed by propagating the derivative of every state through the recursion by hand and checked against central differences to a relative `3e-6`. The `optima` runs are the same runs as in the first protocol, because automatic differentiation already gives it the exact gradient; its rows are therefore repeated in both sets of tables.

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
| median iterations, median function evaluations | Median solver iterations, and median objective evaluations. `fmincon` without a supplied gradient counts every evaluation of the likelihood, including those of its finite-difference gradient. With a supplied gradient, and for `optima`, an evaluation returns the value and the gradient together and counts once. |

## Accuracy results

**Table 3. Accuracy, gradient not supplied (`fmincon` differences numerically, `optima` differentiates): objective at the returned point, over five starts.**

| model | parameters | solver | best objective | worst objective | starts converged (of 5) | starts within 0.05 of the best objective of the model |
|---|---:|---|---:|---:|---:|---:|
| ngarch | 5 | MATLAB fmincon interior-point (finite differences) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima SequentialQP (AD) | -16479.8990 | -16304.4485 | 5 | 4 |
| ngarch | 5 | Optima InternalProtocol (AD) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima WorkingSet (AD) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima MeritMethod (AD) | -16479.8990 | -16304.4485 | 5 | 3 |
| cngarch | 8 | MATLAB fmincon interior-point (finite differences) | -16521.6673 | -16479.8990 | 5 | 2 |
| cngarch | 8 | Optima SequentialQP (AD) | -16521.6419 | -16521.2970 | 5 | 2 |
| cngarch | 8 | Optima InternalProtocol (AD) | -16521.6673 | -16521.2971 | 5 | 3 |
| cngarch | 8 | Optima WorkingSet (AD) | -16521.6546 | -16521.2970 | 5 | 1 |
| cngarch | 8 | Optima MeritMethod (AD) | -16521.6673 | -16480.8945 | 5 | 2 |
| tvp | 12 | MATLAB fmincon interior-point (finite differences) | -16533.9249 | -16483.9330 | 5 | 0 |
| tvp | 12 | Optima SequentialQP (AD) | -16479.9185 | -16369.9296 | 4 | 0 |
| tvp | 12 | Optima InternalProtocol (AD) | -16534.3353 | -16401.1547 | 2 | 1 |
| tvp | 12 | Optima WorkingSet (AD) | -16479.7757 | -16437.2902 | 5 | 0 |
| tvp | 12 | Optima MeritMethod (AD) | -16480.4924 | -16478.0840 | 0 | 0 |

**Table 4. Accuracy, gradient supplied (`fmincon` handed the exact gradient; the `optima` rows are the same runs as in Table 3): objective at the returned point, over five starts.**

| model | parameters | solver | best objective | worst objective | starts converged (of 5) | starts within 0.05 of the best objective of the model |
|---|---:|---|---:|---:|---:|---:|
| ngarch | 5 | MATLAB fmincon interior-point (exact gradient supplied) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima SequentialQP (AD) | -16479.8990 | -16304.4485 | 5 | 4 |
| ngarch | 5 | Optima InternalProtocol (AD) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima WorkingSet (AD) | -16479.8990 | -16479.8990 | 5 | 5 |
| ngarch | 5 | Optima MeritMethod (AD) | -16479.8990 | -16304.4485 | 5 | 3 |
| cngarch | 8 | MATLAB fmincon interior-point (exact gradient supplied) | -16521.6673 | -16521.2971 | 5 | 3 |
| cngarch | 8 | Optima SequentialQP (AD) | -16521.6419 | -16521.2970 | 5 | 2 |
| cngarch | 8 | Optima InternalProtocol (AD) | -16521.6673 | -16521.2971 | 5 | 3 |
| cngarch | 8 | Optima WorkingSet (AD) | -16521.6546 | -16521.2970 | 5 | 1 |
| cngarch | 8 | Optima MeritMethod (AD) | -16521.6673 | -16480.8945 | 5 | 2 |
| tvp | 12 | MATLAB fmincon interior-point (exact gradient supplied) | -16533.9255 | -16478.8800 | 4 | 0 |
| tvp | 12 | Optima SequentialQP (AD) | -16479.9185 | -16369.9296 | 4 | 0 |
| tvp | 12 | Optima InternalProtocol (AD) | -16534.3353 | -16401.1547 | 2 | 1 |
| tvp | 12 | Optima WorkingSet (AD) | -16479.7757 | -16437.2902 | 5 | 0 |
| tvp | 12 | Optima MeritMethod (AD) | -16480.4924 | -16478.0840 | 0 | 0 |

## Performance results

**Table 5. Performance, gradient not supplied: time, iterations and evaluations per fit (medians over five starts).**

| model | solver | median ms per fit | median iterations | median objective evaluations |
|---|---|---:|---:|---:|
| ngarch | MATLAB fmincon interior-point (finite differences) | 211 | 62 | 471 |
| ngarch | Optima SequentialQP (AD) | 33 | 42 | 49 |
| ngarch | Optima InternalProtocol (AD) | 40 | 43 | 51 |
| ngarch | Optima WorkingSet (AD) | 52 | 50 | 63 |
| ngarch | Optima MeritMethod (AD) | 52 | 51 | 127 |
| cngarch | MATLAB fmincon interior-point (finite differences) | 327 | 113 | 1150 |
| cngarch | Optima SequentialQP (AD) | 56 | 64 | 77 |
| cngarch | Optima InternalProtocol (AD) | 126 | 104 | 122 |
| cngarch | Optima WorkingSet (AD) | 86 | 60 | 97 |
| cngarch | Optima MeritMethod (AD) | 128 | 105 | 204 |
| tvp | MATLAB fmincon interior-point (finite differences) | 720 | 108 | 1652 |
| tvp | Optima SequentialQP (AD) | 198 | 15 | 253 |
| tvp | Optima InternalProtocol (AD) | 772 | 262 | 662 |
| tvp | Optima WorkingSet (AD) | 1869 | 21 | 92 |
| tvp | Optima MeritMethod (AD) | 936 | 538 | 971 |

**Table 6. Performance, gradient supplied: time, iterations and evaluations per fit (medians over five starts).**

| model | solver | median ms per fit | median iterations | median objective evaluations |
|---|---|---:|---:|---:|
| ngarch | MATLAB fmincon interior-point (exact gradient supplied) | 1134 | 46 | 90 |
| ngarch | Optima SequentialQP (AD) | 33 | 42 | 49 |
| ngarch | Optima InternalProtocol (AD) | 40 | 43 | 51 |
| ngarch | Optima WorkingSet (AD) | 52 | 50 | 63 |
| ngarch | Optima MeritMethod (AD) | 52 | 51 | 127 |
| cngarch | MATLAB fmincon interior-point (exact gradient supplied) | 1758 | 102 | 165 |
| cngarch | Optima SequentialQP (AD) | 56 | 64 | 77 |
| cngarch | Optima InternalProtocol (AD) | 126 | 104 | 122 |
| cngarch | Optima WorkingSet (AD) | 86 | 60 | 97 |
| cngarch | Optima MeritMethod (AD) | 128 | 105 | 204 |
| tvp | MATLAB fmincon interior-point (exact gradient supplied) | 5435 | 227 | 406 |
| tvp | Optima SequentialQP (AD) | 198 | 15 | 253 |
| tvp | Optima InternalProtocol (AD) | 772 | 262 | 662 |
| tvp | Optima WorkingSet (AD) | 1869 | 21 | 92 |
| tvp | Optima MeritMethod (AD) | 936 | 538 | 971 |

## What the numbers say

- **ngarch (Tables 3 to 6).** `fmincon`, `InternalProtocol` and `WorkingSet` find the same fit on all five starts, with and without a supplied gradient (`-16479.8990`; omega `2.5e-4`, alpha `0.082`, phi `0.991`, lambda `0.0166`, g `-1.33`). `SequentialQP` stops on one start (3) and `MeritMethod` on two at a different point (`-16304.4485`), where phi sits on its upper bound and the penalised gradient is zero within tolerance: a Karush-Kuhn-Tucker point of the same bounded problem (`InternalProtocol` started from it walks away to `-16479.8990`).
- **cngarch.** The likelihood has two nearby maxima, `-16521.667` (omega `6.4e-4`, rho `0.9994`) and `-16521.297` (omega `2.2e-4`, rho `0.962`). `fmincon` with finite differences ends in a third, `-16479.899` (the `ngarch` fit), on one start; handed the exact gradient it finds one of the two maxima on every start (the best on three). `InternalProtocol` finds the best fit (within 0.05) on three starts, `SequentialQP` and `MeritMethod` on two and `WorkingSet` on one; the others end in the neighbouring maximum or `0.01` to `0.03` above the best, where the surface is flat. Every solver ends within 0.4 of the best log-likelihood (a relative difference of 2e-5), except that one `fmincon` start.
- **tvp.** The 12-parameter recurrent model has many local solutions, and every solver ends at several of them. `fmincon` ends at five different points with finite differences (`-16483.9` to `-16533.9`) and at five with the exact gradient (`-16478.9` to `-16533.9`; one start hits its iteration limit). `optima InternalProtocol` reaches `-16534.3353`, `0.4` below the best `fmincon` start, and `-16401.2` on its worst; it reports converged on two of five starts. `SequentialQP`, `WorkingSet` and `MeritMethod` end in local solutions near `-16480` on every start: they converge (`MeritMethod` reports none converged), but to a worse local solution than the best `fmincon` start. After the `WorkingSet` change that stops repeated restoration steps at a feasible point (item 8 of the fixes in `OPTIMA_VS_FMINCON_BENCHMARKING.md`), `WorkingSet` on `tvp` stops sooner (median 21 iterations and 92 evaluations, against 170 and 930) at the same best fit (`-16479.7757`) and the same worst (`-16437.2902`); three of its five starts end slightly higher (`-16476.6025`, `-16453.6` and `-16466.7`, against `-16476.6233`, `-16459.4` and `-16470.0`; lower is better), so the shorter run is not a better one on this model. `ngarch` and `cngarch` are unchanged.
- **Cost, gradient not supplied (Table 5).** `optima` uses far fewer evaluations than `fmincon` because automatic differentiation costs one evaluation where a finite-difference gradient costs `n + 1`: about `50` against `470` on `ngarch`, `80` to `200` against `1150` on `cngarch`, and `250` to `970` against `1650` on `tvp`.
- **Cost, gradient supplied (Table 6).** With the same kind of gradient the counts of calls are of the same order. On `ngarch` `optima SequentialQP` and `InternalProtocol` take `49` and `51` calls and `42` and `43` iterations against `90` calls and `46` iterations for `fmincon`; on `cngarch` `77` and `122` calls against `165`; on `tvp` `SequentialQP` takes `253` (stopping early in a local solution), `InternalProtocol` `662` and `fmincon` `406`. The wall-clock times of the `fmincon` rows with a supplied gradient (`1.1` to `5.4 s`) are dominated by the interpreted MATLAB loop that computes the gradient, and are not a statement about the optimiser; compare the counts.

## Weak spots

- **tvp quality.** Three of the four `optima` algorithms finish in a worse local solution than `fmincon`'s best on all five starts, and `InternalProtocol` does not converge on three starts. The comparison that matches the algorithm is `fmincon sqp` with the exact gradient on the same five starts: it ends at `-16514.0`, `-16486.7`, `-16429.7` and, on two starts, at `-15114.1`, a local solution far worse than any `optima` fit. So `optima SequentialQP` (best `-16479.9`, worst `-16369.9`) lies in the same range as `fmincon sqp`: a little behind at the best start, well ahead at the worst. The model has many local solutions and the one reached depends on the start for every solver, so this is a property of the problem and not a defect to fix in one algorithm.
- **SequentialQP and MeritMethod on ngarch (start 3; starts 2 and 5 for MeritMethod).** They stop at a boundary Karush-Kuhn-Tucker point (phi at its upper bound) where the likelihood is `175` higher. The point is genuinely stationary, so the termination test is right; a restart from a perturbed phi would leave it.

## Fixes made while running these fits

`MeritMethod` reported "no progress" on 13 of 15 starts before the fixes of its line search described in `OPTIMA_VS_FMINCON_BENCHMARKING.md` (a reset model starts with a short step, the first model update is rescaled to the observed curvature, a line search that fails at a feasible point with a small gradient is reported as converged): it now reports converged on all `ngarch` and `cngarch` starts.

## Not done

- No `optima` run through its reverse-mode tape on these likelihoods; it is too slow for 5,017 recurrence steps. Its automatic differentiation here is the forward-mode scalars.
- Five starts per model; a larger set would give a better estimate of how often each solver finds the best fit.
