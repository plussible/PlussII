#include "codecs.h"
#include "layout.h"

#include "../core/image.h"

#include <memory>
#include <string>
#include <vector>

#include <webp/decode.h>
#include <webp/encode.h>

namespace pluss::ai::insight::detail {

::pluss::Series decode_webp(const std::uint8_t* data, std::size_t size, ImageReadMode mode) {
  WebPBitstreamFeatures features;
  PLUSS_CHECK(WebPGetFeatures(data, size, &features) == VP8_STATUS_OK, "insight::decode: not a readable WebP file");
  PLUSS_CHECK(!features.has_animation, "insight::decode: animated WebP files are not supported");
  const bool alpha = features.has_alpha != 0;
  int width = 0;
  int height = 0;
  const std::unique_ptr<std::uint8_t, decltype(&WebPFree)> pixels(
      alpha ? WebPDecodeRGBA(data, size, &width, &height) : WebPDecodeRGB(data, size, &width, &height), &WebPFree);
  PLUSS_CHECK(pixels, "insight::decode: the WebP file could not be decoded");

  const std::int64_t channels = alpha ? 4 : 3;
  ::pluss::Series image = blank({channels, height, width}, ::pluss::ScalarType::UInt8);
  for (std::int64_t y = 0; y < height; ++y) {
    split_row(pixels.get() + y * width * channels, reinterpret_cast<std::uint8_t*>(image.raw_data()), y, channels,
              height, width);
  }
  // WebP stores colour only, so grey is made from the decoded colour.
  return as_mode(image.slice(0, 0, 3), alpha ? image.slice(0, 3, 4) : ::pluss::Series(), mode);
}

::pluss::Series write_webp(const ::pluss::Series& image, int quality, bool lossless) {
  const std::int64_t height = image.size(1);
  const std::int64_t width = image.size(2);
  PLUSS_CHECK(height <= WEBP_MAX_DIMENSION && width <= WEBP_MAX_DIMENSION,
              "insight::encode_webp: a WebP image is at most " + std::to_string(WEBP_MAX_DIMENSION) + " pixels a side");
  // WebP has no grey format, so a grey image is written with three equal channels.
  const std::uint8_t* planes = reinterpret_cast<const std::uint8_t*>(image.raw_data());
  std::vector<std::uint8_t> pixels(static_cast<std::size_t>(height * width * 3));
  for (std::int64_t i = 0; i < height * width; ++i) {
    for (std::int64_t c = 0; c < 3; ++c) pixels[i * 3 + c] = planes[(image.size(0) == 3 ? c * height * width : 0) + i];
  }
  const int w = static_cast<int>(width);
  const int h = static_cast<int>(height);
  std::uint8_t* output = nullptr;
  const std::size_t size = lossless ? WebPEncodeLosslessRGB(pixels.data(), w, h, 3 * w, &output)
                                    : WebPEncodeRGB(pixels.data(), w, h, 3 * w, static_cast<float>(quality), &output);
  const std::unique_ptr<std::uint8_t, decltype(&WebPFree)> held(output, &WebPFree);
  PLUSS_CHECK(size > 0, "insight::encode_webp: the image could not be encoded");
  return file_bytes(output, size);
}

}  // namespace pluss::ai::insight::detail
