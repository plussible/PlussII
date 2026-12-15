# `pluss::ai::sonic` features

What models learn from: spectra, mel and cepstral features, and measures of loudness, pitch and speech.

| Task | Call |
| --- | --- |
| Frequencies over time | [`spectrogram`](features/spectrogram.md), [`to_db`](features/to_db.md) |
| Mel bands and coefficients | [`mel_spectrogram`](features/mel_spectrogram.md), [`mfcc`](features/mfcc.md) |
| Evenly spaced coefficients | [`lfcc`](features/lfcc.md) |
| Change over time | [`deltas`](features/deltas.md) |
| Loudness, pitch, start of speech | [`loudness`](features/loudness.md), [`detect_pitch`](features/detect_pitch.md), [`trim_silence`](features/trim_silence.md) |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

features/spectrogram
features/SpectrogramOptions
features/to_db
features/mel_filters
features/mel_spectrogram
features/MelOptions
features/mfcc
features/MfccOptions
features/linear_filters
features/lfcc
features/LfccOptions
features/deltas
features/loudness
features/detect_pitch
features/PitchSearch
features/trim_silence
features/VoiceOptions
```
<!-- apiref:toctree:end -->
