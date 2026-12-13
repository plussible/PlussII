#pragma once

// Deterministic image transforms. They take [..., channels, height, width] and follow torchvision's functional
// transforms (torchvision.transforms.v2.functional).

#include <pluss/ai/insight/transforms/color.h>
#include <pluss/ai/insight/transforms/convert.h>
#include <pluss/ai/insight/transforms/geometry.h>
#include <pluss/ai/insight/transforms/random.h>
