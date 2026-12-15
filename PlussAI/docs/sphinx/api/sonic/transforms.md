# `pluss::ai::sonic` transforms

Changing a waveform's rate, speed, duration or pitch, and compressing its values.

| To change | Call |
| --- | --- |
| The sample rate, keeping the sound | [`resample`](transforms/resample.md) |
| Speed and pitch together | [`speed`](transforms/speed.md) |
| Duration, keeping the pitch | [`time_stretch`](transforms/time_stretch.md) |
| Pitch, keeping the duration | [`pitch_shift`](transforms/pitch_shift.md) |
| Samples into a few levels, and back | [`mulaw_encode`](transforms/mulaw_encode.md), [`mulaw_decode`](transforms/mulaw_decode.md) |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

transforms/resample
transforms/speed
transforms/time_stretch
transforms/pitch_shift
transforms/mulaw_encode
transforms/mulaw_decode
transforms/ResampleOptions
transforms/PitchOptions
```
<!-- apiref:toctree:end -->
