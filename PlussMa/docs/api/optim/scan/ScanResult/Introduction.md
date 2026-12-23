<!-- generated from Introduction.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `optim::ScanResult`

What a scan returns: every run, the distinct solutions with the best first, and counts of converged and failed runs.

## Signature

```cpp
class optim::ScanResult;
```

## Construction

[`scan`](../scan.md) returns it; it is not built by hand.

## Methods

| Method | What it does |
|---|---|
| [`best`](best.md) | The lowest-objective solution. |
| [`converged`](converged.md) | How many runs converged. |
| [`failed`](failed.md) | How many runs raised an error. |
| [`runs`](runs.md) | Every run, in the order of the starts. |
| [`solutions`](solutions.md) | The distinct solutions, lowest objective first. |

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="best.html">
    <span class="label">Next</span>
    <span class="title">best</span>
  </a>
</div>
<!-- apiref:nav:end -->
