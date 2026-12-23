<!-- generated from scan.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# Scanning from many starting points

Run any solver from many starting points and read the result: the best fit, every distinct local solution and how often it was reached, and what each start did. The starts come from a grid, from a sampled box or from a list; the solver is any callable, including `optima`.

## The Surface

| Symbol | What it is |
|---|---|
| [`ScanOptions`](scan/ScanOptions.md) | How a scan merges solutions and runs: merge tolerance, parallel or in order, number of threads, whether unconverged runs count. |
| [`ScanOutcome`](scan/ScanOutcome.md) | What one solver run reports to a scan: its final point, objective, convergence flag, counts and message. |
| [`ScanResult`](scan/ScanResult.md) | What a scan returns: every run, the distinct solutions with the best first, and counts of converged and failed runs. |
| [`ScanRun`](scan/ScanRun.md) | One run of a scan: the starting point, its outcome, and whether the solver raised an error. |
| [`ScanSolution`](scan/ScanSolution.md) | A distinct local solution found by a scan, with how many runs ended there. |
| [`grid_starts`](scan/grid_starts.md) | Builds the starting points of a grid: every combination of the values listed for each parameter. |
| [`outcome`](scan/outcome.md) | Turns the result of an `optima` run into the `ScanOutcome` that `scan` gathers. |
| [`sample_starts`](scan/sample_starts.md) | Builds starting points spread evenly over a box between lower and upper bounds, the same for the same seed. |
| [`scan`](scan/scan.md) | Runs a solver from every starting point in parallel and reports the best fit, every distinct local solution and what each start did. |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

scan/ScanOptions
scan/ScanOutcome
scan/ScanResult
scan/ScanRun
scan/ScanSolution
scan/grid_starts
scan/outcome
scan/sample_starts
scan/scan
```
<!-- apiref:toctree:end -->
