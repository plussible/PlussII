# `optim::scan`: parallel against serial, and whether the answers agree

Date: 2026-12-22. `scan` runs one solver from many starting points, in parallel by default. This report measures what the parallel run gains over running the starts in order, and checks that the two give the same numbers.

## Environment

Apple M1 Pro, 10 cores, 16 GB, macOS, built with `pluss`, on the `main` that includes the striped tape locks. The machine was shared throughout: load average 20 to 90 on 10 cores. Ratios under about 3 between whole runs are noise here.

The solver is `optima` (the default algorithm) on the negative log-likelihood of a GARCH(1,1) recurrence, written with `Series` arithmetic and differentiated by the tape. Starts are Latin-hypercube samples over the box `omega` in [1e-8, 1e-3], `alpha` in [0, 0.5], `beta` in [0, 0.99].

## Performance

**Performance: whole scan, serial against parallel**

| objective | starts | serial | parallel | speed-up |
|---|---|---|---|---|
| 800-step recurrence | 16 | 135 s | 64 s | 2.1 |
| 800-step recurrence | 16 | 106 s | 51 s | 2.1 |
| 150-step recurrence, before the striped tape locks | 64 | 19 to 30 s | 22 s | none |
| 150-step recurrence, after the striped tape locks | 64 | 17.1 to 17.3 s | 4.6 to 5.5 s | 3.1 to 3.7 |

Before the striped tape locks a taped scan did not speed up at all, since every thread waited on the one tape lock. After them it does. The gain is about 3 to 4 times on 10 cores and about 2 times in the first rows, where each run is long and the machine was busiest, so the numbers are indicative, not a limit of the method.

## Accuracy

**Accuracy: parallel and serial scans compared run by run**

| scan | runs | bit-identical | different |
|---|---|---|---|
| 24 starts, 200-step recurrence, serial against parallel | 24 | 24 | 0 |

Compared for each run: the final objective, the parameters `omega` and `beta`, the iteration count and the evaluation count, bit for bit. Each start has its own parameters and its own tape and the result is stored at the position of its start, so the order in which threads finish cannot change a number. The parameter `alpha` and the iteration trace were not compared. The result is for this objective; an objective that shares tape leaves between threads would sum in an unfixed order.

All 64 starts of the 64-start scan reached 4 solutions with the same best value (9.0833814863769842) in all four runs. A flat likelihood such as the 200-step one above ends at a different point from every start, so the list of distinct solutions has one entry per start there.

## Not measured

Scaling against the number of threads, and scans of objectives that do not use the tape (forward-mode or hand-supplied gradients), which have no shared lock to wait on.
