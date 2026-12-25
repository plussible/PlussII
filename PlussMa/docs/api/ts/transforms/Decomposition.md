<!-- generated from Decomposition.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `pluss::subsp::stats::ts::Decomposition`

Result of `ts::decompose`.

`Decomposition` carries the parts of the series. All of them except `seasonal_cycle` have the length of the input.

## Fields

| Field | Type | Default | Meaning |
|---|---|---|---|
| `observed` | `pluss::Series` | — | The input values. |
| `trend` | `pluss::Series` | — | The centred moving average over one period. Missing (`NaN`) for the first and the last `period / 2` values. |
| `seasonal` | `pluss::Series` | — | The seasonal part: the same `period` values repeated along the series. It averages to 0 (additive) or 1 (multiplicative) over one period. |
| `residual` | `pluss::Series` | — | What is left: observed − trend − seasonal (additive) or observed ÷ (trend × seasonal) (multiplicative). Missing wherever the trend is. |
| `seasonal_cycle` | `pluss::Series` | — | One value for each position in the period, starting at the position of the first observation; its length is the period. |

## Guidance

Subtract `seasonal` from `observed` (additive) or divide by it (multiplicative) to get a seasonally adjusted series. A large residual at some position is worth a look: it is the part that neither the trend nor the pattern explains.

## See Also

- [`decompose`](decompose.md)
- [`DecomposeOptions`](DecomposeOptions.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="DecomposeOptions.html">
    <span class="label">Previous</span>
    <span class="title">DecomposeOptions</span>
  </a>
  <a class="next-link" href="diff.html">
    <span class="label">Next</span>
    <span class="title">diff</span>
  </a>
</div>
<!-- apiref:nav:end -->
