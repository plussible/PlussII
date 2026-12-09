#include "pluss/ai/audible/features/loudness.h"

#include "../core/waveform.h"

#include "pluss/ai/audible/filters/biquad.h"

#include <cmath>
#include <vector>

namespace pluss::ai::audible {
namespace {

// ITU-R BS.1770: the weighting filters, the measurement blocks and the two gates.
constexpr double kShelfDb = 4.0;
constexpr double kShelfHz = 1500.0;
constexpr double kShelfQ = 0.7071067811865476;  // 1 / sqrt(2)
constexpr double kRumbleHz = 38.0;
constexpr double kRumbleQ = 0.5;
constexpr double kBlockSeconds = 0.4;
constexpr double kOverlap = 0.75;
constexpr double kSilenceGate = -70.0;
constexpr double kRelativeGate = -10.0;
constexpr double kOffset = -0.691;
constexpr double kSurroundWeight = 1.41;
constexpr std::int64_t kChannels = 5;
constexpr std::int64_t kFrontChannels = 3;

}  // namespace

Series loudness(const Series& waveform, std::int64_t sample_rate) {
  const ScalarType type = detail::working_type(waveform, "audible::loudness");
  PLUSS_CHECK(waveform.dim() >= 2 && waveform.size(-2) <= kChannels,
              "audible::loudness: expected [..., channels, samples] with at most 5 channels.");
  const auto block = static_cast<std::int64_t>(std::llround(kBlockSeconds * static_cast<double>(sample_rate)));
  const auto step = static_cast<std::int64_t>(std::llround(static_cast<double>(block) * (1 - kOverlap)));
  PLUSS_CHECK(block > 0 && waveform.size(-1) >= block, "audible::loudness: needs at least 0.4 seconds of signal.");

  const Series heard =
      highpass(treble(waveform.to(type), sample_rate, kShelfDb, kShelfHz, kShelfQ), sample_rate, kRumbleHz, kRumbleQ);
  const Series energy = heard.square().unfold(-1, block, step).mean(-1);  // [..., channels, blocks]

  const std::int64_t channels = waveform.size(-2);
  std::vector<double> weights(static_cast<std::size_t>(channels), 1.0);
  for (std::int64_t c = kFrontChannels; c < channels; ++c) weights[static_cast<std::size_t>(c)] = kSurroundWeight;
  const Series weight = detail::placed(
      pluss::make_series(weights, {channels}, Config{}.with_dtype(ScalarType::Float64)), type, waveform.platform());

  const auto level = [](const Series& weighted) { return weighted.log10() * 10.0 + kOffset; };
  const Series blocks = level((energy * weight.unsqueeze(-1)).sum(-2));  // [..., blocks]
  // the mean energy of the blocks a gate lets through, per channel, then weighted
  const auto gated = [&](const Series& open) {
    const Series keep = open.to(type).unsqueeze(-2);
    return ((energy * keep).sum(-1) / keep.sum(-1) * weight).sum(-1);
  };
  const Series audible_blocks = blocks.gt(kSilenceGate);
  const Series threshold = level(gated(audible_blocks)) + kRelativeGate;
  const Series counted = audible_blocks.logical_and(blocks.gt(threshold.unsqueeze(-1)));
  return level(gated(counted)).to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
