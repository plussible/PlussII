#pragma once

// Deterministic image transforms. They take [..., channels, height, width] and follow torchvision's functional
// transforms (torchvision.transforms.v2.functional).

#include <pluss/ai/vision/transforms/color.h>
#include <pluss/ai/vision/transforms/convert.h>
#include <pluss/ai/vision/transforms/geometry.h>
#include <pluss/ai/vision/transforms/random.h>
