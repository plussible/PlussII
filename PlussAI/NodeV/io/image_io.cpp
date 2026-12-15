// The public readers and writers: finding the format, checking the image, and moving bytes to and from files.

#include "codecs.h"

#include "../core/image.h"

#include <pluss/ai/insight/transforms/color.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>

namespace pluss::ai::insight {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

bool starts_with(const std::uint8_t* data, std::size_t size, std::size_t at, const char* magic, std::size_t length) {
  return size >= at + length && std::memcmp(data + at, magic, length) == 0;
}

// `wide` also accepts UInt16 and `floats` also Float32, for the formats that store them.
Series ready_to_encode(const Series& image, const char* op, bool wide = false, bool floats = false) {
  PLUSS_CHECK(image.defined() && image.dim() == 3 && (image.size(0) == 1 || image.size(0) == 3),
              std::string("insight::") + op + ": expected an image shaped [1 or 3, height, width]");
  const ScalarType type = image.scalar_type();
  const bool fits = type == ScalarType::UInt8 || (wide && type == ScalarType::UInt16) ||
                    (floats && type == ScalarType::Float32);
  PLUSS_CHECK(fits, std::string("insight::") + op + ": expected a " +
                        (floats ? "UInt8, UInt16 or Float32" : wide ? "UInt8 or UInt16" : "UInt8") +
                        " image; convert it with to_dtype");
  return (image.is_cpu() ? image : image.to(::pluss::pCPU, type)).contiguous();
}

}  // namespace

namespace detail {

Series file_bytes(const std::uint8_t* data, std::size_t size) {
  Series bytes = blank({static_cast<std::int64_t>(size)}, ScalarType::UInt8);
  std::memcpy(bytes.raw_data(), data, size);
  return bytes;
}

namespace {

template <class T>
Series filled(const std::vector<std::int64_t>& shape, ScalarType dtype, T value) {
  Series x = blank(shape, dtype);
  std::fill_n(reinterpret_cast<T*>(x.raw_data()), x.numel(), value);
  return x;
}

// The alpha of a pixel that hides everything behind it.
Series opaque(const Series& color) {
  std::vector<std::int64_t> shape = shape_of(color);
  shape[shape.size() - 3] = 1;
  const ScalarType dtype = color.scalar_type();
  if (dtype == ScalarType::UInt8) return filled<std::uint8_t>(shape, dtype, 255);
  if (dtype == ScalarType::UInt16) return filled<std::uint16_t>(shape, dtype, 65535);
  return filled<float>(shape, dtype, 1.0f);
}

// Grey for a picture just read. Unlike the grayscale transform, which drops fractions, this
// rounds, so a grey picture stored as colour comes back exactly.
Series file_grey(const Series& color) {
  const ScalarType dtype = color.scalar_type();
  if (dtype == ScalarType::Float32) return grayscale(color);
  constexpr double kWeights = 0.2989 + 0.587 + 0.114;  // of the grayscale transform
  return (grayscale(color.to(::pluss::pCPU, ScalarType::Float32)) / kWeights + 0.5).to(::pluss::pCPU, dtype);
}

}  // namespace

Series as_mode(const Series& color, const Series& alpha, ImageReadMode mode) {
  const std::int64_t axis = color.dim() - 3;
  const bool unchanged = mode == ImageReadMode::Unchanged;
  const bool grey = mode == ImageReadMode::Gray || mode == ImageReadMode::GrayAlpha;
  const bool rgb = mode == ImageReadMode::Rgb || mode == ImageReadMode::Rgba;
  Series out = color;
  if (grey && color.size(axis) == 3) out = file_grey(color);
  if (rgb && color.size(axis) == 1) out = color.unite({color, color}, axis);
  const bool wants_alpha = mode == ImageReadMode::GrayAlpha || mode == ImageReadMode::Rgba ||
                           (unchanged && alpha.defined());
  if (!wants_alpha) return out.contiguous();
  return out.unite({alpha.defined() ? alpha : opaque(out)}, axis).contiguous();
}

}  // namespace detail

Series decode(const Series& bytes, ImageReadMode mode) {
  PLUSS_CHECK(bytes.defined() && bytes.dim() == 1 && bytes.numel() > 0 && bytes.scalar_type() == ScalarType::UInt8,
              "insight::decode: expected the bytes of a file as a one-dimensional UInt8 Series");
  const Series held = (bytes.is_cpu() ? bytes : bytes.to(::pluss::pCPU, ScalarType::UInt8)).contiguous();
  const std::uint8_t* data = reinterpret_cast<const std::uint8_t*>(held.raw_data());
  const std::size_t size = static_cast<std::size_t>(held.numel());
  if (starts_with(data, size, 0, "\xFF\xD8\xFF", 3)) return detail::decode_jpeg(data, size, mode);
  if (starts_with(data, size, 0, "\x89PNG\r\n\x1a\n", 8)) return detail::decode_png(data, size, mode);
  if (starts_with(data, size, 0, "RIFF", 4) && starts_with(data, size, 8, "WEBPVP8", 7)) {
    return detail::decode_webp(data, size, mode);
  }
  if (starts_with(data, size, 0, "GIF87a", 6) || starts_with(data, size, 0, "GIF89a", 6)) {
    return detail::decode_gif(data, size, mode);
  }
  if (starts_with(data, size, 0, "II*\0", 4) || starts_with(data, size, 0, "MM\0*", 4)) {
    return detail::decode_tiff(data, size, mode);
  }
  PLUSS_FAIL("insight::decode: unsupported image encoding; JPEG, PNG, WebP, GIF and TIFF are supported");
}

Series load(const std::string& path, ImageReadMode mode) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  PLUSS_CHECK(file, "insight::load: cannot open '" + path + "'");
  const std::streamoff length = file.tellg();
  PLUSS_CHECK(length > 0, "insight::load: '" + path + "' is empty");
  Series bytes = detail::blank({static_cast<std::int64_t>(length)}, ScalarType::UInt8);
  file.seekg(0);
  file.read(reinterpret_cast<char*>(bytes.raw_data()), length);
  PLUSS_CHECK(file, "insight::load: could not read '" + path + "'");
  return decode(bytes, mode);
}

Series encode_jpeg(const Series& image, int quality) {
  PLUSS_CHECK(quality >= 1 && quality <= 100, "insight::encode_jpeg: quality must be between 1 and 100");
  return detail::write_jpeg(ready_to_encode(image, "encode_jpeg"), quality);
}

Series encode_png(const Series& image, int compression) {
  PLUSS_CHECK(compression >= 0 && compression <= 9, "insight::encode_png: compression must be between 0 and 9");
  return detail::write_png(ready_to_encode(image, "encode_png", true), compression);
}

Series encode_webp(const Series& image, int quality, bool lossless) {
  PLUSS_CHECK(quality >= 1 && quality <= 100, "insight::encode_webp: quality must be between 1 and 100");
  return detail::write_webp(ready_to_encode(image, "encode_webp"), quality, lossless);
}

Series encode_gif(const Series& image, int delay) {
  PLUSS_CHECK(delay >= 0, "insight::encode_gif: the delay cannot be negative");
  PLUSS_CHECK(image.defined() && (image.dim() == 3 || image.dim() == 4),
              "insight::encode_gif: expected [1 or 3, height, width] or [frames, 1 or 3, height, width]");
  const Series frames = image.dim() == 3 ? image.unsqueeze(0) : image;
  PLUSS_CHECK(frames.size(0) > 0, "insight::encode_gif: no frames");
  PLUSS_CHECK((frames.size(1) == 1 || frames.size(1) == 3) && frames.scalar_type() == ScalarType::UInt8,
              "insight::encode_gif: expected UInt8 pictures with 1 or 3 channels");
  return detail::write_gif((frames.is_cpu() ? frames : frames.to(::pluss::pCPU, ScalarType::UInt8)).contiguous(), delay);
}

Series encode_tiff(const Series& image, int compression) {
  PLUSS_CHECK(compression >= 0 && compression <= 9, "insight::encode_tiff: compression must be between 0 and 9");
  return detail::write_tiff(ready_to_encode(image, "encode_tiff", true, true), compression);
}

void save(const std::string& path, const Series& image, int quality) {
  const std::size_t dot = path.find_last_of('.');
  std::string extension = dot == std::string::npos ? std::string() : path.substr(dot + 1);
  std::transform(extension.begin(), extension.end(), extension.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  Series bytes;
  if (extension == "jpg" || extension == "jpeg") bytes = encode_jpeg(image, quality);
  if (extension == "png") bytes = encode_png(image);
  if (extension == "webp") bytes = encode_webp(image, quality);
  if (extension == "gif") bytes = encode_gif(image);
  if (extension == "tif" || extension == "tiff") bytes = encode_tiff(image);
  PLUSS_CHECK(bytes.defined(),
              "insight::save: the path must end in .jpg, .jpeg, .png, .webp, .gif, .tif or .tiff, got '" + path + "'");
  std::ofstream file(path, std::ios::binary);
  PLUSS_CHECK(file, "insight::save: cannot write '" + path + "'");
  file.write(reinterpret_cast<const char*>(bytes.raw_data()), bytes.numel());
  PLUSS_CHECK(file, "insight::save: could not write '" + path + "'");
}

}  // namespace pluss::ai::insight
