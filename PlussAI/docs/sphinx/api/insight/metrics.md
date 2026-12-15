# `pluss::ai::insight` metrics

Scoring what a model made. [`psnr`](metrics/psnr.md) and [`ssim`](metrics/ssim.md) compare pictures with the true ones; [`DetectionMetric`](metrics/DetectionMetric.md) scores a detector with the mean average precision.

| Page | What it does |
| --- | --- |
| [`psnr`](metrics/psnr.md) | Error in decibels |
| [`ssim`](metrics/ssim.md), [`SsimOptions`](metrics/SsimOptions.md) | Structural similarity |
| [`DetectionMetric`](metrics/DetectionMetric.md), [`DetectionMetric::Result`](metrics/Result.md) | Mean average precision |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

metrics/psnr
metrics/ssim
metrics/SsimOptions
metrics/DetectionMetric
metrics/Result
```
<!-- apiref:toctree:end -->
