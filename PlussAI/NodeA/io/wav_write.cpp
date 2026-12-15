#include "pluss/ai/sonic/io/wav.h"

#include "riff.h"

#include <limits>

namespace pluss::ai::sonic {

void save(const std::string& path, const Series& waveform, std::int64_t sample_rate, Encoding encoding) {
  PLUSS_CHECK(waveform.defined() && (waveform.dim() == 1 || waveform.dim() == 2),
              "sonic::save: expected [channels, samples] or [samples].");
  PLUSS_CHECK(sample_rate > 0 && sample_rate <= std::numeric_limits<std::int32_t>::max(),
              "sonic::save: the sample rate must be positive.");
  const ScalarType given = waveform.scalar_type();
  const bool floating = given == ScalarType::Float16 || given == ScalarType::BFloat16 ||
                        given == ScalarType::Float32 || given == ScalarType::Float64;
  if (encoding == Encoding::Same) {
    PLUSS_CHECK(floating || given == ScalarType::UInt8 || given == ScalarType::Int16 || given == ScalarType::Int32,
                "sonic::save: " + std::string(pluss::codem::dtype_of(given).name) + " samples have no WAV form; "
                "convert them to a floating type, UInt8, Int16 or Int32.");
    encoding = given == ScalarType::UInt8     ? Encoding::Pcm8
               : given == ScalarType::Int16   ? Encoding::Pcm16
               : given == ScalarType::Int32   ? Encoding::Pcm32
               : given == ScalarType::Float64 ? Encoding::Float64
                                              : Encoding::Float32;
  }
  const bool to_float = encoding == Encoding::Float32 || encoding == Encoding::Float64;
  // integer samples are written as they are, into the encoding that holds their type
  const bool as_is = (given == ScalarType::UInt8 && encoding == Encoding::Pcm8) ||
                     (given == ScalarType::Int16 && encoding == Encoding::Pcm16) ||
                     (given == ScalarType::Int32 && (encoding == Encoding::Pcm32 || encoding == Encoding::Pcm24));
  PLUSS_CHECK(floating || as_is, "sonic::save: integer samples are written in their own encoding; convert them to "
                                 "floating -1..1 to store another.");

  const std::int64_t channels = waveform.dim() == 1 ? 1 : waveform.size(0);
  const std::int64_t frames = waveform.size(-1);
  PLUSS_CHECK(channels > 0 && channels <= std::numeric_limits<std::uint16_t>::max(),
              "sonic::save: a WAV file holds 1 to 65535 channels.");
  Series x = waveform.to(pluss::pCPU).reshape({channels, frames}).transpose(0, 1).contiguous();
  const std::int64_t width = detail::bytes_of(encoding);
  if (to_float) {
    x = x.to(encoding == Encoding::Float32 ? ScalarType::Float32 : ScalarType::Float64);
  } else if (floating) {
    // the full scale of the target, with -1 reaching its lowest value and +1 held at its highest
    const double scale = static_cast<double>(std::int64_t{1} << (8 * width - 1));
    PLUSS_CHECK(!x.isnan().any().item<bool>(), "sonic::save: an integer encoding cannot store NaN samples.");
    Series scaled = (x.to(ScalarType::Float64) * scale).round().clamp(-scale, scale - 1.0);
    if (encoding == Encoding::Pcm8) x = (scaled + scale).to(ScalarType::UInt8);
    else if (encoding == Encoding::Pcm16) x = scaled.to(ScalarType::Int16);
    else if (encoding == Encoding::Pcm24) x = (scaled * 256.0).to(ScalarType::Int32);
    else x = scaled.to(ScalarType::Int32);
  }
  x = x.contiguous();

  const std::int64_t data_bytes = frames * channels * width;
  PLUSS_CHECK(data_bytes <= std::numeric_limits<std::uint32_t>::max() - 64,
              "sonic::save: a WAV file holds less than 4 GB.");
  std::vector<char> out;
  const auto tag = [&](const char* id) { out.insert(out.end(), id, id + 4); };
  tag("RIFF");
  detail::put<std::uint32_t>(out, static_cast<std::uint32_t>(4 + 2 * detail::kChunkBytes + detail::kFormatBytes + data_bytes + data_bytes % 2));
  tag("WAVE");
  tag("fmt ");
  detail::put<std::uint32_t>(out, static_cast<std::uint32_t>(detail::kFormatBytes));
  detail::put<std::uint16_t>(out, to_float ? detail::kIeeeFloat : detail::kPcm);
  detail::put<std::uint16_t>(out, static_cast<std::uint16_t>(channels));
  detail::put<std::uint32_t>(out, static_cast<std::uint32_t>(sample_rate));
  detail::put<std::uint32_t>(out, static_cast<std::uint32_t>(sample_rate * channels * width));
  detail::put<std::uint16_t>(out, static_cast<std::uint16_t>(channels * width));
  detail::put<std::uint16_t>(out, static_cast<std::uint16_t>(8 * width));
  tag("data");
  detail::put<std::uint32_t>(out, static_cast<std::uint32_t>(data_bytes));

  const auto* from = reinterpret_cast<const char*>(x.raw_data());
  if (encoding == Encoding::Pcm24) {
    for (std::int64_t i = 0; i < frames * channels; ++i) {
      out.insert(out.end(), from + 4 * i + 1, from + 4 * i + 4);
    }
  } else {
    out.insert(out.end(), from, from + data_bytes);
  }
  if (data_bytes % 2) out.push_back(0);

  std::ofstream file(path, std::ios::binary);
  file.write(out.data(), static_cast<std::streamsize>(out.size()));
  PLUSS_CHECK(file.good(), "sonic::save: cannot write '" + path + "'.");
}

}  // namespace pluss::ai::sonic
