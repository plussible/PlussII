# `pluss::ai::insight` geometry

Changing which pixels a picture has: resizing, cropping, flipping, padding, turning and other affine warps. Each transform that moves pixels also has a form for [`Boxes`](geometry/Boxes.md).

| Page | What it does |
| --- | --- |
| [`resize`](geometry/resize.md), [`resized_crop`](geometry/resized_crop.md) | Change the size |
| [`crop`](geometry/crop.md), [`center_crop`](geometry/center_crop.md), [`pad`](geometry/pad.md) | Cut or grow |
| [`hflip`](geometry/hflip.md), [`vflip`](geometry/vflip.md) | Mirror |
| [`rotate`](geometry/rotate.md), [`affine`](geometry/affine.md) | Turn, shear, scale, move |
| [`ResizeOptions`](geometry/ResizeOptions.md), [`WarpOptions`](geometry/WarpOptions.md), [`Boxes`](geometry/Boxes.md), [`InterpolationMode`](geometry/InterpolationMode.md), [`PadMode`](geometry/PadMode.md) | Options and types |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

geometry/InterpolationMode
geometry/PadMode
geometry/pad
geometry/ResizeOptions
geometry/WarpOptions
geometry/Boxes
geometry/resize
geometry/crop
geometry/center_crop
geometry/resized_crop
geometry/hflip
geometry/vflip
geometry/rotate
geometry/affine
```
<!-- apiref:toctree:end -->
