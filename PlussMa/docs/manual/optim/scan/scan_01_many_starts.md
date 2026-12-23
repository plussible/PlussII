<!-- generated from scan_01_many_starts.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# Scanning from Many Starting Points

A local solver ends at the minimum nearest its start. When an objective has several minima, or when the start is only a guess, one run does not tell you whether there is a better answer elsewhere. `scan` runs a solver from many starting points, in parallel, and reads out the distinct minima, how often each was reached, and what every start did. After this chapter you can build a set of starts, scan any solver over them, read the result, compare algorithms on the same starts, and avoid the three ways a scan's answer is misread.

Every program is complete and its output is the output of that program.

## The pieces

All live in `pluss::subsp::math::optim`.

| Piece | What it is |
|---|---|
| `grid_starts(axes)` | Every combination of the values listed for each parameter. |
| `sample_starts(lower, upper, count, seed)` | `count` starts spread evenly over a box, the same for the same seed. |
| `scan(solve, starts, options)` | Runs `solve` from each start and gathers the result. `solve` is any callable from a start to an `optima` result or a `ScanOutcome`. |
| `ScanResult` | `best()`, `solutions()`, `runs()`, `converged()`, `failed()`. |

## Programs

- [Many starting points](scan_01_many_starts/many_starts.md)

## Checklist

1. A few parameters with known sensible values: `grid_starts`. Many parameters, or vectors: `sample_starts`.
2. Write the solver as a lambda that captures the problem and the options by reference; it must be safe to call from several threads.
3. Read `solutions()` for the minima and `reached` for how wide each basin is; read `failed()` and `converged()` before trusting the count.
4. If a solution looks listed twice or two minima look fused, change `merge_tolerance`.
5. Refine the `best()` point with a tighter solve if you need more digits.

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

scan_01_many_starts/many_starts
```
<!-- apiref:toctree:end -->
