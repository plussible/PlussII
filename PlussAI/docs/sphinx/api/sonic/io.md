# `pluss::ai::sonic` sound files

Reading and writing WAV files. A waveform is a Series of shape `[channels, samples]`, and its sample rate travels beside
it in an [`Audio`](io/Audio.md).

| Task | Call |
| --- | --- |
| Read the samples | [`load`](io/load.md) |
| Ask what a file holds | [`info`](io/info.md) |
| Write a waveform | [`save`](io/save.md) |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

io/load
io/info
io/save
io/Audio
io/AudioInfo
io/Encoding
```
<!-- apiref:toctree:end -->
