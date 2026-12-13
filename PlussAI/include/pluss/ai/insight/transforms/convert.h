#pragma once

// Changing the numbers an image is made of: its dtype and its scale.

#include <pluss/core.h>

namespace pluss::ai::insight {

// Converts between UInt8, UInt16, Float32 and Float64. With scale, the value range follows the dtype: the integer
// types use their whole range and the float types 0..1.
::pluss::Series to_dtype(const ::pluss::Series& image, ::pluss::ScalarType dtype, bool scale = false);

// (image - mean) / std channel by channel, for float images. mean and std hold one value, or one per channel.
::pluss::Series normalize(const ::pluss::Series& image, ::pluss::RangeView<double> mean,
                          ::pluss::RangeView<double> std);

}  // namespace pluss::ai::insight
