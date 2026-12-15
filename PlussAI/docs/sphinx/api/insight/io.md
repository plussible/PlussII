# `pluss::ai::insight` io

Reading and writing image files: JPEG, PNG, WebP, GIF and TIFF.

| Page | What it does |
| --- | --- |
| [`load`](io/load.md), [`decode`](io/decode.md) | Read a file, or the bytes of one |
| [`save`](io/save.md) | Write a file, the format chosen by its extension |
| [`encode_jpeg`](io/encode_jpeg.md), [`encode_png`](io/encode_png.md), [`encode_webp`](io/encode_webp.md), [`encode_gif`](io/encode_gif.md), [`encode_tiff`](io/encode_tiff.md) | Make the bytes of a file |
| [`ImageReadMode`](io/ImageReadMode.md) | The channels a read gives |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

io/ImageReadMode
io/decode
io/load
io/encode_jpeg
io/encode_png
io/encode_webp
io/encode_gif
io/encode_tiff
io/save
```
<!-- apiref:toctree:end -->
