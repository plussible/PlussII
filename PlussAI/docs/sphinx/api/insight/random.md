# `pluss::ai::insight` random

Random augmentations: each draws its settings, applies them, and has a form for [`Boxes`](../geometry/Boxes.md) that makes the same draw when given the same seed. After `pluss::rng_seed`, a program draws the same sequence on every run.

| Page | What it does |
| --- | --- |
| [`random::crop`](random/crop.md), [`random::resized_crop`](random/resized_crop.md) | A window at a random place, or of random area and shape |
| [`random::hflip`](random/hflip.md), [`random::vflip`](random/vflip.md) | Mirror with some probability |
| [`random::rotate`](random/rotate.md), [`random::affine`](random/affine.md) | Random turns, moves, scales and shears |
| [`random::color_jitter`](random/color_jitter.md) | Random colour changes |
| [`CropRange`](random/CropRange.md), [`AffineRange`](random/AffineRange.md), [`Jitter`](random/Jitter.md) | The ranges the draws come from |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

random/CropRange
random/AffineRange
random/Jitter
random/crop
random/hflip
random/vflip
random/resized_crop
random/rotate
random/affine
random/color_jitter
```
<!-- apiref:toctree:end -->
