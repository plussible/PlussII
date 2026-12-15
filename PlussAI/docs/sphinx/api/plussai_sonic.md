# PlussAI `sonic`

`pluss::ai::sonic` is audio on Series: reading and writing sound files, resampling, filtering, the spectral features
models learn from, augmentation, synthesis, metrics and the text a speech recognizer needs.

```cpp
#include <pluss/ai/sonic.h>

namespace sonic = pluss::ai::sonic;
```

A waveform is a floating Series laid out as `[channels, samples]`; a batch adds a leading dimension, and a plain
`[samples]` Series is one channel. Calls compute where the waveform is and in its type, so move or convert it with
`.to(...)`.

```{toctree}
:maxdepth: 3

sonic/io
sonic/transforms
sonic/filters
sonic/features
sonic/synthesis
sonic/augment
sonic/metrics
sonic/text
sonic/datasets
```
