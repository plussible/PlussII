# PlussAI `insight`

`pluss::ai::insight` is computer vision on Series: reading and writing image files, transforming and augmenting
pictures, drawing on them, working with boxes and masks, datasets of pictures and the metrics that score a model's
results.

```cpp
#include <pluss/ai/insight.h>

namespace insight = pluss::ai::insight;
```

An image is a Series laid out as `[channels, height, width]`; a batch adds a leading dimension. Decoded images are
`UInt8` (`UInt16` for 16-bit files) with values 0 to 255; `to_dtype(image, Float32, true)` turns them into `Float32`
in 0 to 1. Calls compute where the image is, on the CPU or a GPU.

```{toctree}
:maxdepth: 3

insight/io
insight/convert
insight/color
insight/geometry
insight/random
insight/ops
insight/convert
insight/color
insight/geometry
insight/random
insight/ops
insight/geometry
insight/random
insight/ops
insight/random
insight/ops
insight/ops
```
