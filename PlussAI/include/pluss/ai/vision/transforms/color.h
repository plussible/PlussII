#pragma once

// Colour transforms.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::vision {

// The luma of an RGB image, 0.2989 R + 0.587 G + 0.114 B, in the image's dtype. channels is 1, or 3 to repeat the
// luma over three channels. A one-channel image is taken to be grey already.
::pluss::Series grayscale(const ::pluss::Series& image, std::int64_t channels = 1);

// The adjustments of torchvision, on images with 1 or 3 channels; the result keeps the dtype and is held to its range
// (0..255, 0..65535, or 0..1 for floating point). A factor of 1 leaves the image as it is.

// factor times every value.
::pluss::Series adjust_brightness(const ::pluss::Series& image, double factor);

// factor of the image and (1 - factor) of the mean of its grey version.
::pluss::Series adjust_contrast(const ::pluss::Series& image, double factor);

// factor of the image and (1 - factor) of its grey version. A one-channel image is returned unchanged.
::pluss::Series adjust_saturation(const ::pluss::Series& image, double factor);

// Turns the hue by `shift` of a full circle, -0.5 to 0.5; 0 leaves it. A one-channel image is returned unchanged.
::pluss::Series adjust_hue(const ::pluss::Series& image, double shift);

}  // namespace pluss::ai::vision
