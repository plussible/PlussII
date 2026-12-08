#include "codecs.h"
#include "layout.h"

#include "../core/image.h"

#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include <jpeglib.h>

namespace pluss::ai::vision::detail {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

// libjpeg reports errors by calling back; the callback jumps to where the codec can clean up and throw.
struct Failure {
  jpeg_error_mgr base;
  std::jmp_buf back;
  char message[JMSG_LENGTH_MAX];
};

void on_error(j_common_ptr codec) {
  Failure* failure = reinterpret_cast<Failure*>(codec->err);
  (*codec->err->format_message)(codec, failure->message);
  std::longjmp(failure->back, 1);
}

void ignore_message(j_common_ptr) {}

// Running out of data means the file is cut short; libjpeg would otherwise make up the rest of the picture.
boolean on_truncated(j_decompress_ptr codec) {
  Failure* failure = reinterpret_cast<Failure*>(codec->err);
  std::snprintf(failure->message, sizeof(failure->message), "the image is incomplete or truncated");
  std::longjmp(failure->back, 1);
}

// CMYK files to RGB as Pillow and torchvision convert them: each ink is scaled by the black channel and removed.
std::uint8_t without_ink(int black, int inverse_ink) {
  int v = black * inverse_ink + 128;
  v = ((v >> 8) + v) >> 8;
  const int left = black - v;
  return static_cast<std::uint8_t>(left < 0 ? 0 : (left > 255 ? 255 : left));
}

void cmyk_line(const std::uint8_t* from, std::uint8_t* to, std::int64_t width, std::int64_t channels) {
  for (std::int64_t i = 0; i < width; ++i) {
    const int black = from[i * 4 + 3];
    const int r = without_ink(black, 255 - from[i * 4 + 0]);
    const int g = without_ink(black, 255 - from[i * 4 + 1]);
    const int b = without_ink(black, 255 - from[i * 4 + 2]);
    if (channels == 3) {
      to[i * 3 + 0] = static_cast<std::uint8_t>(r);
      to[i * 3 + 1] = static_cast<std::uint8_t>(g);
      to[i * 3 + 2] = static_cast<std::uint8_t>(b);
    } else {
      to[i] = static_cast<std::uint8_t>((r * 19595 + g * 38470 + b * 7471 + 0x8000) >> 16);
    }
  }
}

}  // namespace

Series decode_jpeg(const std::uint8_t* data, std::size_t size, ImageReadMode mode) {
  PLUSS_CHECK(mode == ImageReadMode::Unchanged || mode == ImageReadMode::Gray || mode == ImageReadMode::Rgb,
              "vision::decode: a JPEG file can be read Unchanged, Gray or Rgb");
  // Everything with a destructor is declared before setjmp, so that the jump back skips none of them.
  jpeg_decompress_struct codec{};
  Failure failure{};
  Series image;
  std::vector<std::uint8_t> line;
  std::vector<std::uint8_t> converted;

  codec.err = jpeg_std_error(&failure.base);
  failure.base.error_exit = on_error;
  failure.base.output_message = ignore_message;
  if (setjmp(failure.back)) {
    jpeg_destroy_decompress(&codec);
    PLUSS_FAIL(std::string("vision::decode: ") + failure.message);
  }
  jpeg_create_decompress(&codec);
  jpeg_mem_src(&codec, data, static_cast<unsigned long>(size));
  codec.src->fill_input_buffer = on_truncated;
  jpeg_read_header(&codec, TRUE);

  std::int64_t channels = codec.num_components;
  bool from_cmyk = false;
  if (mode != ImageReadMode::Unchanged) {
    channels = mode == ImageReadMode::Gray ? 1 : 3;
    from_cmyk = codec.jpeg_color_space == JCS_CMYK || codec.jpeg_color_space == JCS_YCCK;
    codec.out_color_space = from_cmyk ? JCS_CMYK : (channels == 1 ? JCS_GRAYSCALE : JCS_RGB);
  }
  jpeg_start_decompress(&codec);
  const std::int64_t height = codec.output_height;
  const std::int64_t width = codec.output_width;
  image = blank({channels, height, width}, ScalarType::UInt8);
  std::uint8_t* planes = reinterpret_cast<std::uint8_t*>(image.raw_data());
  line.resize(static_cast<std::size_t>(width * codec.output_components));
  if (from_cmyk) converted.resize(static_cast<std::size_t>(width * channels));

  while (codec.output_scanline < codec.output_height) {
    const std::int64_t row = codec.output_scanline;
    JSAMPROW target = line.data();
    jpeg_read_scanlines(&codec, &target, 1);
    if (from_cmyk) {
      cmyk_line(line.data(), converted.data(), width, channels);
      split_row(converted.data(), planes, row, channels, height, width);
    } else {
      split_row(line.data(), planes, row, channels, height, width);
    }
  }
  jpeg_finish_decompress(&codec);
  jpeg_destroy_decompress(&codec);
  return image;
}

Series write_jpeg(const Series& image, int quality) {
  const std::int64_t channels = image.size(0);
  const std::int64_t height = image.size(1);
  const std::int64_t width = image.size(2);
  jpeg_compress_struct codec{};
  Failure failure{};
  unsigned char* buffer = nullptr;
  unsigned long length = 0;
  std::vector<std::uint8_t> line(static_cast<std::size_t>(width * channels));

  codec.err = jpeg_std_error(&failure.base);
  failure.base.error_exit = on_error;
  failure.base.output_message = ignore_message;
  if (setjmp(failure.back)) {
    jpeg_destroy_compress(&codec);
    std::free(buffer);
    PLUSS_FAIL(std::string("vision::encode_jpeg: ") + failure.message);
  }
  jpeg_create_compress(&codec);
  codec.image_width = static_cast<JDIMENSION>(width);
  codec.image_height = static_cast<JDIMENSION>(height);
  codec.input_components = static_cast<int>(channels);
  codec.in_color_space = channels == 1 ? JCS_GRAYSCALE : JCS_RGB;
  jpeg_set_defaults(&codec);
  jpeg_set_quality(&codec, quality, TRUE);
  jpeg_mem_dest(&codec, &buffer, &length);
  jpeg_start_compress(&codec, TRUE);

  const std::uint8_t* planes = reinterpret_cast<const std::uint8_t*>(image.raw_data());
  while (codec.next_scanline < codec.image_height) {
    merge_row(planes, line.data(), codec.next_scanline, channels, height, width);
    JSAMPROW source = line.data();
    jpeg_write_scanlines(&codec, &source, 1);
  }
  jpeg_finish_compress(&codec);
  jpeg_destroy_compress(&codec);

  const std::unique_ptr<unsigned char, decltype(&std::free)> owned(buffer, &std::free);
  return file_bytes(owned.get(), length);
}

}  // namespace pluss::ai::vision::detail
