#include "pluss/ai/audible/io/wav.h"

#include "riff.h"

#include <algorithm>
#include <utility>

namespace pluss::ai::audible {

AudioInfo info(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  return detail::layout_of(file, path).info;
}

Audio load(const std::string& path, bool normalize, std::int64_t start, std::int64_t count) {
  std::ifstream file(path, std::ios::binary);
  const detail::Layout layout = detail::layout_of(file, path);
  const AudioInfo& in = layout.info;
  PLUSS_CHECK(start >= 0 && count >= -1, "audible::load: start must be >= 0 and count >= -1.");
  const std::int64_t first = std::min(start, in.samples);
  const std::int64_t frames = count < 0 ? in.samples - first : std::min(count, in.samples - first);
  const std::int64_t width = detail::bytes_of(in.encoding);
  std::vector<char> raw(static_cast<std::size_t>(frames * in.channels * width));
  if (!raw.empty()) {
    file.seekg(layout.data_at + first * in.channels * width);
    file.read(raw.data(), static_cast<std::streamsize>(raw.size()));
    PLUSS_CHECK(file.good(), "audible::load: '" + path + "' ends early.");
  }

  const ScalarType stored = in.encoding == Encoding::Pcm8    ? ScalarType::UInt8
                            : in.encoding == Encoding::Pcm16 ? ScalarType::Int16
                            : in.encoding == Encoding::Float32 ? ScalarType::Float32
                            : in.encoding == Encoding::Float64 ? ScalarType::Float64
                                                              : ScalarType::Int32;
  Series interleaved = pluss::series::zeros({frames, in.channels}, Config{}.with_dtype(stored));
  if (in.encoding == Encoding::Pcm24) {
    auto* into = static_cast<std::int32_t*>(interleaved.raw_mutable_data());
    for (std::int64_t i = 0; i < frames * in.channels; ++i) {
      std::uint32_t value = 0;
      std::memcpy(reinterpret_cast<char*>(&value) + 1, raw.data() + i * width, width);
      into[i] = static_cast<std::int32_t>(value);
    }
  } else if (!raw.empty()) {
    std::memcpy(interleaved.raw_mutable_data(), raw.data(), raw.size());
  }
  Series waveform = interleaved.transpose(0, 1).contiguous();
  if (normalize) {
    switch (stored) {
      case ScalarType::UInt8: waveform = (waveform.to(ScalarType::Float32) - 128.0) / 128.0; break;
      case ScalarType::Int16: waveform = waveform.to(ScalarType::Float32) / 32768.0; break;
      case ScalarType::Int32: waveform = waveform.to(ScalarType::Float32) / 2147483648.0; break;
      default: break;
    }
  }
  return Audio{std::move(waveform), in.sample_rate};
}

}  // namespace pluss::ai::audible
