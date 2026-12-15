# `pluss::ai::insight` draw

Drawing on pictures: shapes, boxes with names, segmentation masks and a grid of a batch. Every call returns a new picture. Coordinates are in pixels, x to the right and y downwards from the top left corner; a pixel belongs to a shape when its centre is inside it.

| Page | What it does |
| --- | --- |
| [`draw::paint`](draw/paint.md) | Colours the pixels of any mask |
| [`draw::polygon`](draw/polygon.md), [`draw::line`](draw/line.md), [`draw::ellipse`](draw/ellipse.md) | Shapes |
| [`draw::boxes`](draw/boxes.md), [`draw::labelled_boxes`](draw/labelled_boxes.md), [`draw::masks`](draw/masks.md) | Detection and segmentation results |
| [`draw::text`](draw/text.md), [`draw::text_size`](draw/text_size.md) | Words |
| [`draw::grid`](draw/grid.md) | A batch in one picture |
| [`Point`](draw/Point.md), [`Style`](draw/Style.md) | Places and colours |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

draw/Point
draw/Style
draw/paint
draw/polygon
draw/line
draw/ellipse
draw/boxes
draw/text
draw/text_size
draw/labelled_boxes
draw/masks
draw/grid
```
<!-- apiref:toctree:end -->
