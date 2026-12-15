#include "codecs.h"
#include "layout.h"

#include "../core/image.h"

#include <bit>
#include <csetjmp>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include <png.h>

namespace pluss::ai::insight::detail {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

struct Failure {
  char message[256] = {0};
};

void on_error(png_structp codec, png_const_charp message) {
  Failure* failure = static_cast<Failure*>(png_get_error_ptr(codec));
  std::snprintf(failure->message, sizeof(failure->message), "%s", message);
  png_longjmp(codec, 1);
}

void on_warning(png_structp, png_const_charp) {}

struct Source {
  const std::uint8_t* at;
  std::size_t left;
};

void read_bytes(png_structp codec, png_bytep to, png_size_t count) {
  Source* source = static_cast<Source*>(png_get_io_ptr(codec));
  if (source->left < count) png_error(codec, "the image is incomplete or truncated");
  std::memcpy(to, source->at, count);
  source->at += count;
  source->left -= count;
}

void write_bytes(png_structp codec, png_bytep from, png_size_t count) {
  auto* bytes = static_cast<std::vector<std::uint8_t>*>(png_get_io_ptr(codec));
  bytes->insert(bytes->end(), from, from + count);
}

// Asks libpng to deliver the channels of `mode`, and returns how many that is. Grey levels use the usual luma weights.
int request_channels(png_structp codec, png_infop info, ImageReadMode mode, int color, int depth) {
  const bool palette = color == PNG_COLOR_TYPE_PALETTE;
  const bool has_color = (color & PNG_COLOR_MASK_COLOR) != 0;
  const bool want_color = mode == ImageReadMode::Rgb || mode == ImageReadMode::Rgba;
  const bool want_alpha = mode == ImageReadMode::GrayAlpha || mode == ImageReadMode::Rgba;
  bool has_alpha = (color & PNG_COLOR_MASK_ALPHA) != 0;
  if (palette) {
    png_set_palette_to_rgb(codec);
    has_alpha = png_get_valid(codec, info, PNG_INFO_tRNS) != 0;  // expanding the palette turns it into alpha
  }
  if (has_alpha && !want_alpha) png_set_strip_alpha(codec);
  if (!has_alpha && want_alpha) png_set_add_alpha(codec, depth == 16 ? 0xffff : 0xff, PNG_FILLER_AFTER);
  if (want_color && !has_color) png_set_gray_to_rgb(codec);
  if (!want_color && has_color) png_set_rgb_to_gray(codec, 1, 0.2989, 0.587);
  return (want_color ? 3 : 1) + (want_alpha ? 1 : 0);
}

}  // namespace

Series decode_png(const std::uint8_t* data, std::size_t size, ImageReadMode mode) {
  Failure failure;
  Source source{data, size};
  Series image;
  std::vector<png_byte> pixels;
  std::vector<png_bytep> rows;

  png_structp codec = png_create_read_struct(PNG_LIBPNG_VER_STRING, &failure, on_error, on_warning);
  PLUSS_CHECK(codec, "insight::decode: could not start the PNG reader");
  png_infop info = png_create_info_struct(codec);
  if (setjmp(png_jmpbuf(codec))) {
    png_destroy_read_struct(&codec, &info, nullptr);
    PLUSS_FAIL(std::string("insight::decode: ") + failure.message);
  }
  png_set_read_fn(codec, &source, read_bytes);
  png_read_info(codec, info);

  png_uint_32 width = 0;
  png_uint_32 height = 0;
  int depth = 0;
  int color = 0;
  png_get_IHDR(codec, info, &width, &height, &depth, &color, nullptr, nullptr, nullptr);
  if (color == PNG_COLOR_TYPE_GRAY && depth < 8) png_set_expand_gray_1_2_4_to_8(codec);
  // Palette indices stored in fewer than eight bits come out one to a byte.
  if (color == PNG_COLOR_TYPE_PALETTE && depth < 8) png_set_packing(codec);
  if (depth == 16 && std::endian::native == std::endian::little) png_set_swap(codec);
  png_set_interlace_handling(codec);

  int channels = png_get_channels(codec, info);
  const int stored = color == PNG_COLOR_TYPE_GRAY ? static_cast<int>(ImageReadMode::Gray)
                   : color == PNG_COLOR_TYPE_GRAY_ALPHA ? static_cast<int>(ImageReadMode::GrayAlpha)
                   : color == PNG_COLOR_TYPE_RGB ? static_cast<int>(ImageReadMode::Rgb)
                   : color == PNG_COLOR_TYPE_RGB_ALPHA ? static_cast<int>(ImageReadMode::Rgba)
                                                       : -1;
  if (mode != ImageReadMode::Unchanged && stored != static_cast<int>(mode)) {
    channels = request_channels(codec, info, mode, color, depth);
  }
  png_read_update_info(codec, info);

  const std::size_t stride = png_get_rowbytes(codec, info);
  pixels.resize(stride * height);
  rows.resize(height);
  for (png_uint_32 y = 0; y < height; ++y) rows[y] = pixels.data() + stride * y;
  png_read_image(codec, rows.data());
  png_read_end(codec, nullptr);
  png_destroy_read_struct(&codec, &info, nullptr);

  const bool wide = depth == 16;
  image = blank({channels, static_cast<std::int64_t>(height), static_cast<std::int64_t>(width)},
                wide ? ScalarType::UInt16 : ScalarType::UInt8);
  for (std::int64_t y = 0; y < static_cast<std::int64_t>(height); ++y) {
    if (wide) {
      split_row(reinterpret_cast<const std::uint16_t*>(rows[y]), reinterpret_cast<std::uint16_t*>(image.raw_data()), y,
                channels, height, width);
    } else {
      split_row(reinterpret_cast<const std::uint8_t*>(rows[y]), reinterpret_cast<std::uint8_t*>(image.raw_data()), y,
                channels, height, width);
    }
  }
  return image;
}

Series write_png(const Series& image, int compression) {
  const std::int64_t channels = image.size(0);
  const std::int64_t height = image.size(1);
  const std::int64_t width = image.size(2);
  Failure failure;
  std::vector<std::uint8_t> encoded;
  const bool wide = image.scalar_type() == ScalarType::UInt16;
  std::vector<std::uint8_t> line(static_cast<std::size_t>(width * channels) * (wide ? 2 : 1));

  png_structp codec = png_create_write_struct(PNG_LIBPNG_VER_STRING, &failure, on_error, on_warning);
  PLUSS_CHECK(codec, "insight::encode_png: could not start the PNG writer");
  png_infop info = png_create_info_struct(codec);
  if (setjmp(png_jmpbuf(codec))) {
    png_destroy_write_struct(&codec, &info);
    PLUSS_FAIL(std::string("insight::encode_png: ") + failure.message);
  }
  png_set_write_fn(codec, &encoded, write_bytes, nullptr);
  png_set_IHDR(codec, info, static_cast<png_uint_32>(width), static_cast<png_uint_32>(height), wide ? 16 : 8,
               channels == 1 ? PNG_COLOR_TYPE_GRAY : PNG_COLOR_TYPE_RGB, PNG_INTERLACE_NONE,
               PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
  png_set_compression_level(codec, compression);
  png_write_info(codec, info);
  if (wide && std::endian::native == std::endian::little) png_set_swap(codec);  // PNG stores 16-bit values big-endian
  for (std::int64_t y = 0; y < height; ++y) {
    if (wide) {
      merge_row(reinterpret_cast<const std::uint16_t*>(image.raw_data()), reinterpret_cast<std::uint16_t*>(line.data()),
                y, channels, height, width);
    } else {
      merge_row(reinterpret_cast<const std::uint8_t*>(image.raw_data()), line.data(), y, channels, height, width);
    }
    png_write_row(codec, line.data());
  }
  png_write_end(codec, info);
  png_destroy_write_struct(&codec, &info);

  return file_bytes(encoded.data(), encoded.size());
}

}  // namespace pluss::ai::insight::detail
