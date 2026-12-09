#include "riff.h"

#include <algorithm>

namespace pluss::ai::audible::detail {
namespace {

[[nodiscard]] Encoding encoding_of_(std::uint16_t format, std::uint16_t bits, const std::string& path) {
  if (format == kPcm && bits == 8) return Encoding::Pcm8;
  if (format == kPcm && bits == 16) return Encoding::Pcm16;
  if (format == kPcm && bits == 24) return Encoding::Pcm24;
  if (format == kPcm && bits == 32) return Encoding::Pcm32;
  if (format == kIeeeFloat && bits == 32) return Encoding::Float32;
  if (format == kIeeeFloat && bits == 64) return Encoding::Float64;
  PLUSS_FAIL("audible: '" + path + "' stores samples in a form that is not supported yet (format " +
             std::to_string(format) + ", " + std::to_string(bits) + " bits). PCM 8, 16, 24, 32 and float 32, 64 are.");
}

}  // namespace

Layout layout_of(std::ifstream& file, const std::string& path) {
  PLUSS_CHECK(file.good(), "audible: cannot open '" + path + "'.");
  file.seekg(0, std::ios::end);
  const std::int64_t size = file.tellg();
  const auto read_at = [&](std::int64_t at, char* into, std::int64_t count) {
    file.seekg(at);
    file.read(into, count);
    PLUSS_CHECK(file.good(), "audible: '" + path + "' ends early.");
  };

  char head[kHeaderBytes];
  PLUSS_CHECK(size >= kHeaderBytes, "audible: '" + path + "' is not a WAV file.");
  read_at(0, head, kHeaderBytes);
  PLUSS_CHECK(std::memcmp(head, "RIFF", 4) == 0 && std::memcmp(head + 8, "WAVE", 4) == 0,
              "audible: '" + path + "' is not a WAV file. Only WAV is supported yet.");

  Layout layout;
  bool have_format = false;
  std::int64_t block = 0;
  for (std::int64_t at = kHeaderBytes; at + kChunkBytes <= size;) {
    char chunk[kChunkBytes];
    read_at(at, chunk, kChunkBytes);
    const std::int64_t length = read_as<std::uint32_t>(chunk + 4);
    const std::int64_t body = at + kChunkBytes;
    if (std::memcmp(chunk, "fmt ", 4) == 0) {
      PLUSS_CHECK(length >= kFormatBytes && body + length <= size, "audible: '" + path + "' has a broken format chunk.");
      std::vector<char> f(static_cast<std::size_t>(length));
      read_at(body, f.data(), length);
      std::uint16_t format = read_as<std::uint16_t>(f.data());
      if (format == kExtensible && length >= kSubFormatAt + 2) format = read_as<std::uint16_t>(f.data() + kSubFormatAt);
      layout.info.channels = read_as<std::uint16_t>(f.data() + 2);
      layout.info.sample_rate = read_as<std::uint32_t>(f.data() + 4);
      layout.info.encoding = encoding_of_(format, read_as<std::uint16_t>(f.data() + 14), path);
      block = layout.info.channels * bytes_of(layout.info.encoding);
      PLUSS_CHECK(layout.info.channels > 0 && layout.info.sample_rate > 0,
                  "audible: '" + path + "' declares no channels or no sample rate.");
      have_format = true;
    } else if (std::memcmp(chunk, "data", 4) == 0) {
      PLUSS_CHECK(have_format, "audible: '" + path + "' has samples before it says what they are.");
      // a writer that was cut off may promise more than the file holds; read what is there
      layout.info.samples = std::min(length, size - body) / block;
      layout.data_at = body;
      return layout;
    }
    at = body + length + (length % 2);  // chunks start on even bytes
  }
  PLUSS_FAIL("audible: '" + path + "' has no samples.");
}

}  // namespace pluss::ai::audible::detail
