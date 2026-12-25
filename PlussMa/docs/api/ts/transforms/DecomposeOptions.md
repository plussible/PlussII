<!-- generated from DecomposeOptions.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `pluss::subsp::stats::ts::DecomposeOptions`

Options of `ts::decompose`.

`DecomposeOptions` selects how the trend, the seasonal part and the residual combine.

## Fields

| Field | Type | Default | Meaning |
|---|---|---|---|
| `model` | `ts::DecomposeModel` | `Additive` | `Additive`: observed = trend + seasonal + residual, the seasonal part averages to 0 over one period, and the residual is a difference. `Multiplicative`: observed = trend × seasonal × residual, the seasonal part averages to 1, and the residual is a ratio near 1. Choose the multiplicative model when the swing of the pattern grows with the level of the series; it needs every value to be positive. |

## Guidance

Look at the series first: if the repeating swing keeps about the same size as the level rises, leave the default. If the swing widens as the level rises, use `Multiplicative`.

## See Also

- [`decompose`](decompose.md)
- [`Decomposition`](Decomposition.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="decompose.html">
    <span class="label">Previous</span>
    <span class="title">decompose</span>
  </a>
  <a class="next-link" href="Decomposition.html">
    <span class="label">Next</span>
    <span class="title">Decomposition</span>
  </a>
</div>
<!-- apiref:nav:end -->
