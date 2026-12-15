# `pluss::ai::insight` ops

Operations for finding objects: box geometry, non-maximum suppression, anchors, the offsets a detector predicts, and telling apart the objects in a mask. Boxes are `[N, 4]` corners, `x1, y1, x2, y2`, in pixels.

| Page | What it does |
| --- | --- |
| [`ops::box_convert`](ops/box_convert.md), [`ops::box_area`](ops/box_area.md), [`ops::clip_boxes`](ops/clip_boxes.md), [`ops::keep_large`](ops/keep_large.md), [`ops::mask_boxes`](ops/mask_boxes.md) | Box basics |
| [`ops::box_iou`](ops/box_iou.md), [`ops::box_loss`](ops/box_loss.md) | Overlap of boxes and the loss built on it |
| [`ops::nms`](ops/nms.md), [`ops::batched_nms`](ops/batched_nms.md) | Drop repeated boxes |
| [`ops::grid_points`](ops/grid_points.md), [`ops::grid_anchors`](ops/grid_anchors.md), [`ops::encode_boxes`](ops/encode_boxes.md), [`ops::decode_boxes`](ops/decode_boxes.md), [`ops::match_boxes`](ops/match_boxes.md) | What a detector trains on |
| [`ops::connected_components`](ops/connected_components.md) | Objects of a mask |
| [`Objects`](ops/Objects.md), [`BoxFormat`](ops/BoxFormat.md), [`Overlap`](ops/Overlap.md) | Types |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

ops/BoxFormat
ops/Overlap
ops/Objects
ops/box_convert
ops/box_area
ops/box_iou
ops/box_loss
ops/clip_boxes
ops/keep_large
ops/mask_boxes
ops/nms
ops/batched_nms
ops/grid_points
ops/grid_anchors
ops/encode_boxes
ops/decode_boxes
ops/match_boxes
ops/connected_components
```
<!-- apiref:toctree:end -->
