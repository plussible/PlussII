# `pluss::ai::insight` datasets

Datasets of pictures for a `pluss::loader::DataLoader`: pictures sorted by class, pictures with masks, pairs of pictures, and pictures with boxes. Files are read when a batch asks for them.

| Page | What it does |
| --- | --- |
| [`read_input`](datasets/read_input.md) | One picture as a model takes it |
| [`ImageFolder`](datasets/ImageFolder.md), [`ImageFolderOptions`](datasets/ImageFolderOptions.md) | Classification |
| [`SegmentationFolder`](datasets/SegmentationFolder.md), [`SegmentationOptions`](datasets/SegmentationOptions.md) | Segmentation |
| [`PairedFolder`](datasets/PairedFolder.md), [`PairedOptions`](datasets/PairedOptions.md) | Picture to picture |
| [`DetectionSet`](datasets/DetectionSet.md), [`DetectionFolder`](datasets/DetectionFolder.md), [`CocoDetection`](datasets/CocoDetection.md), [`DetectionOptions`](datasets/DetectionOptions.md) | Detection |
| [`split_objects`](datasets/split_objects.md) | Takes a detection batch apart |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

datasets/read_input
datasets/ImageFolderOptions
datasets/SegmentationOptions
datasets/PairedOptions
datasets/DetectionOptions
datasets/ImageFolder
datasets/SegmentationFolder
datasets/PairedFolder
datasets/DetectionSet
datasets/DetectionFolder
datasets/CocoDetection
datasets/split_objects
datasets/DetectionFolder/Introduction
datasets/CocoDetection/Introduction
```
<!-- apiref:toctree:end -->
