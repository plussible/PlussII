# `pluss::ai::sonic` filters

Filtering a waveform in time. Every filter works along the last dimension, starts from silence, keeps the shape and type,
and is differentiable.

| Task | Call |
| --- | --- |
| Keep low or high frequencies | [`lowpass`](filters/lowpass.md), [`highpass`](filters/highpass.md) |
| Keep or remove a band | [`bandpass`](filters/bandpass.md), [`bandreject`](filters/bandreject.md) |
| Raise or lower one end of the spectrum | [`treble`](filters/treble.md), [`bass`](filters/bass.md) |
| Prepare speech for analysis, and undo it | [`preemphasis`](filters/preemphasis.md), [`deemphasis`](filters/deemphasis.md) |
| Your own coefficients | [`lfilter`](filters/lfilter.md) |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

filters/lowpass
filters/highpass
filters/bandpass
filters/bandreject
filters/treble
filters/bass
filters/preemphasis
filters/deemphasis
filters/lfilter
```
<!-- apiref:toctree:end -->
