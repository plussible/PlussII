<!-- generated from ForecastBand.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `pluss::subsp::stats::ts::ForecastBand`

A forecast with its prediction band: the result of `ArimaFit::interval` and `SarimaFit::interval`.

`ForecastBand` carries, for each step ahead, the point forecast, the lower and upper edge of the band, and the standard error the band is built from. Every series has one value per step, in the order of the steps.

## Fields

| Field | Type | Default | Meaning |
|---|---|---|---|
| `mean` | `pluss::Series` | — | The point forecast, the same values `forecast` returns. |
| `lower` | `pluss::Series` | — | `mean` minus the normal quantile of `level` times `se`. |
| `upper` | `pluss::Series` | — | `mean` plus the same amount. |
| `se` | `pluss::Series` | — | The standard error of each forecast step. It grows with the step, and for a differenced model it keeps growing. |
| `level` | `double` | 0.95 | The level the band was built for: the chance that a new value falls inside its band, if the model is right. |

## Guidance

The band describes the spread of future values given the fitted model; it does not allow for the uncertainty of the estimated coefficients. A wider `level` widens every band in the same proportion. Draw it with `Pane::band` from `lower` and `upper` and the forecast line from `mean`.

## See Also

- [`ArimaFit`](ArimaFit.md): `interval`
- [`SarimaFit`](SarimaFit.md): `interval`

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ArimaOptions.html">
    <span class="label">Previous</span>
    <span class="title">ArimaOptions</span>
  </a>
  <a class="next-link" href="Sarima.html">
    <span class="label">Next</span>
    <span class="title">Sarima</span>
  </a>
</div>
<!-- apiref:nav:end -->
