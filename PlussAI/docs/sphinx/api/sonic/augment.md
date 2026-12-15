# `pluss::ai::sonic` augmentation

Changes that make training data more varied.

| Task | Call |
| --- | --- |
| Room effects and echoes | [`fft_convolve`](augment/fft_convolve.md) |
| Noise | [`add_noise`](augment/add_noise.md) |
| Level and edges | [`gain`](augment/gain.md), [`fade`](augment/fade.md) |
| Hide part of a spectrogram | [`mask_frequency`](augment/mask_frequency.md), [`mask_time`](augment/mask_time.md) |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

augment/fft_convolve
augment/fade
augment/FadeOptions
augment/gain
augment/mask_frequency
augment/mask_time
augment/MaskOptions
augment/add_noise
```
<!-- apiref:toctree:end -->
