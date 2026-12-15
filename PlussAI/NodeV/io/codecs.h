#pragma once

// One decoder and encoder per file format, working on bytes in memory. image_io.cpp picks among them.

#include <pluss/ai/insight/io.h>

#include <cstddef>
#include <cstdint>

namespace pluss::ai::insight::detail {

::pluss::Series decode_jpeg(const std::uint8_t* data, std::size_t size, ImageReadMode mode);
::pluss::Series decode_png(const std::uint8_t* data, std::size_t size, ImageReadMode mode);
::pluss::Series decode_webp(const std::uint8_t* data, std::size_t size, ImageReadMode mode);
::pluss::Series decode_gif(const std::uint8_t* data, std::size_t size, ImageReadMode mode);
::pluss::Series decode_tiff(const std::uint8_t* data, std::size_t size, ImageReadMode mode);

// The largest image a file may ask us to make: a small damaged file can claim any size.
inline constexpr std::int64_t kMostPixelBytes = std::int64_t{1} << 31;

// Colour ([..., 1 or 3, height, width]) and alpha ([..., 1, height, width], or undefined) as `mode` asks for them.
::pluss::Series as_mode(const ::pluss::Series& color, const ::pluss::Series& alpha, ImageReadMode mode);

// `image` has been checked: contiguous, [1 or 3, height, width], on the CPU; UInt8, and for PNG and TIFF also UInt16
// (TIFF also Float32).
::pluss::Series write_jpeg(const ::pluss::Series& image, int quality);
::pluss::Series write_png(const ::pluss::Series& image, int compression);
::pluss::Series write_webp(const ::pluss::Series& image, int quality, bool lossless);
// `image` is [frames, 1 or 3, height, width].
::pluss::Series write_gif(const ::pluss::Series& image, int delay);
::pluss::Series write_tiff(const ::pluss::Series& image, int compression);

// Finished file bytes as the one-dimensional UInt8 Series the encoders return.
::pluss::Series file_bytes(const std::uint8_t* data, std::size_t size);

}  // namespace pluss::ai::insight::detail
