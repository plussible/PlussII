#pragma once

// Computer vision on Series: reading and writing images, transforming them, drawing on them and working with boxes.
//
// An image is a Series laid out as [channels, height, width]; a batch adds a leading dimension. Decoded images are
// UInt8 (UInt16 for 16-bit PNG files) with values 0..255; vision::to_dtype(image, Float32, /*scale=*/true) turns them into
// Float32 in 0..1.

#include <pluss/ai/vision/datasets.h>
#include <pluss/ai/vision/draw.h>
#include <pluss/ai/vision/io.h>
#include <pluss/ai/vision/metrics.h>
#include <pluss/ai/vision/ops.h>
#include <pluss/ai/vision/transforms.h>
