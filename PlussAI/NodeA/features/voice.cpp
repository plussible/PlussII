#include "pluss/ai/audible/features/voice.h"

#include "../core/waveform.h"

#include <pluss/detail/result_read.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

namespace pluss::ai::audible {
namespace {

// SoX adds this to the log of a band's power so that an ordinary noise floor lands near zero.
constexpr double kMeasureOffset = 21.0;
// SoX never uses a shorter transform than this.
constexpr std::int64_t kShortestTransform = 16;

// The sizes, in samples or bins, that the options come to.
struct Plan {
  std::int64_t length, transform, period, history, gap, lead, low_bin, high_bin, low_quefrency, high_quefrency, boot;
};

[[nodiscard]] std::int64_t rounded_(double value) { return static_cast<std::int64_t>(value + 0.5); }

[[nodiscard]] Plan plan_(std::int64_t sample_rate, const VoiceOptions& o) {
  PLUSS_CHECK(sample_rate > 0 && o.measure_rate > 0 && o.search_time > 0 && o.trigger_time > 0 &&
                  o.noise_up_time > 0 && o.noise_down_time > 0 && o.smooth_time > 0 && o.highpass_hz >= 0 &&
                  o.lowpass_hz > o.highpass_hz && o.low_pitch_hz > 0 && o.high_pitch_hz > o.low_pitch_hz,
              "audible::trim_silence: needs positive times and rates, with each low frequency below its high one.");
  const auto rate = static_cast<double>(sample_rate);
  Plan p{};
  p.length = rounded_(rate * 2.0 / o.measure_rate);
  p.transform = kShortestTransform;
  while (p.transform < p.length) p.transform *= 2;
  p.period = rounded_(rate / o.measure_rate);
  p.history = static_cast<std::int64_t>(std::ceil(o.search_time * o.measure_rate));
  p.gap = rounded_(o.allowed_gap * o.measure_rate);
  p.lead = rounded_(o.lead_time * rate);
  p.low_bin = std::max<std::int64_t>(rounded_(o.highpass_hz / rate * static_cast<double>(p.transform)), 1);
  p.high_bin = std::min(rounded_(o.lowpass_hz / rate * static_cast<double>(p.transform)), p.transform / 2);
  p.low_quefrency = static_cast<std::int64_t>(std::ceil(rate * 0.5 / o.high_pitch_hz));
  p.high_quefrency = std::min(static_cast<std::int64_t>(std::floor(rate * 0.5 / o.low_pitch_hz)), p.transform / 4);
  p.boot = static_cast<std::int64_t>(o.boot_time * o.measure_rate - 0.5);
  PLUSS_CHECK(p.low_bin < p.high_bin && p.low_quefrency < p.high_quefrency,
              "audible::trim_silence: the frequency limits leave nothing to measure at this sample rate.");
  return p;
}

// A periodic Hann window scaled by 2 / sqrt(size).
[[nodiscard]] Series window_(std::int64_t size, ScalarType type, Platform platform) {
  const Series angle = detail::ramp(size) * (2.0 * std::numbers::pi / static_cast<double>(size));
  const Series window = (angle.cos() * -0.5 + 0.5) * (2.0 / std::sqrt(static_cast<double>(size)));
  return detail::placed(window, type, platform);
}

// How strongly each channel looks voiced in each frame, [frames, channels]: spectral subtraction of a noise estimate
// that follows the signal up slowly and down quickly, then the power in the cepstrum where voice pitch falls. Each
// frame's noise estimate depends on the one before, so the frames are walked in order.
[[nodiscard]] Series measures_(const Series& x, const Plan& p, const VoiceOptions& o) {
  const ScalarType type = x.scalar_type();
  const Platform platform = x.platform();
  const Config here = Config{}.with_dtype(type).with_platform(platform);
  const std::int64_t channels = x.size(0), bins = p.high_bin - p.low_bin;

  // the frames start every period; their spectra are taken all at once
  const std::int64_t frames = (x.size(1) - p.length - 1) / p.period + 1;
  const Series cut = x.slice(1, 0, p.length + (frames - 1) * p.period).unfold(1, p.length, p.period);
  const Series magnitudes = (cut * window_(p.length, type, platform))
                                .rfft(p.transform, -1)
                                .slice(2, p.low_bin, p.high_bin)
                                .abs();  // [channels, frames, bins]
  const Series lifter = window_(bins, type, platform);
  const Series before = pluss::series::zeros({channels, p.low_bin}, here);
  const Series after = pluss::series::zeros({channels, p.transform / 2 - p.high_bin}, here);

  const double rate = o.measure_rate;
  const double noise_up = std::exp(-1.0 / (o.noise_up_time * rate));
  const double noise_down = std::exp(-1.0 / (o.noise_down_time * rate));
  const double smooth = std::exp(-1.0 / (o.smooth_time * rate));
  Series spectrum = pluss::series::zeros({channels, bins}, here);
  Series noise = pluss::series::zeros({channels, bins}, here);
  std::vector<Series> powers;
  powers.reserve(static_cast<std::size_t>(frames));
  std::int64_t boot = 0;
  for (std::int64_t f = 0; f < frames; ++f) {
    const bool booting = boot >= 0;
    const double keep = booting ? static_cast<double>(boot) / (1.0 + static_cast<double>(boot)) : smooth;
    spectrum = spectrum * keep + magnitudes.select(1, f) * (1.0 - keep);
    const Series power = spectrum.square();
    if (booting) {
      noise = power;
      boot = boot == p.boot ? -1 : boot + 1;
    } else {
      const Series follow = pluss::series::where(power.gt(noise), pluss::series::zeros_like(power) + noise_up,
                                                 pluss::series::zeros_like(power) + noise_down);
      noise = noise * follow + power * (follow.neg() + 1.0);
    }
    const Series voiced = (power - noise * o.noise_reduction).clamp_min(0.0).sqrt() * lifter;
    const Series cepstrum = before.unite({voiced, after}, 1, true)
                                .rfft(p.transform / 2, -1)
                                .slice(1, p.low_quefrency, p.high_quefrency)
                                .abs();
    powers.push_back(cepstrum.square().sum(1).reshape({1, channels}));
  }
  Series all = powers.front();
  if (frames > 1) {
    std::vector<Series> rest(powers.begin() + 1, powers.end());
    all = all.unite(rest, 0, true);
  }
  // a silent band has log 0 = -inf, which the clamp takes to 0
  return ((all / static_cast<double>(p.high_quefrency - p.low_quefrency)).log() + kMeasureOffset).clamp_min(0.0);
}

}  // namespace

Series trim_silence(const Series& waveform, std::int64_t sample_rate, const VoiceOptions& options) {
  const ScalarType type = detail::working_type(waveform, "audible::trim_silence");
  PLUSS_CHECK(waveform.dim() <= 2, "audible::trim_silence: expected [samples] or [channels, samples].");
  const Plan p = plan_(sample_rate, options);
  const std::int64_t samples = waveform.size(-1);
  const auto from = [&](std::int64_t start) { return waveform.slice(-1, start, samples); };
  if (samples <= p.length) return from(samples);

  const Series x = waveform.to(type).reshape({-1, samples});
  const std::int64_t channels = x.size(0);
  // Where to cut depends on the values, so they are read back once, after all the measuring.
  const Series table = measures_(x, p, options);
  const std::int64_t frames = table.size(0);
  const std::vector<double> measure = [&] {
    const ::pluss::detail::ResultRead reading;
    return table.reshape({-1}).to(Platform::CPU).to(ScalarType::Float64).items<double>();
  }();
  const auto at = [&](std::int64_t frame, std::int64_t channel) {
    return measure[static_cast<std::size_t>(frame * channels + channel)];
  };

  const double blend = std::exp(-1.0 / (options.trigger_time * options.measure_rate));
  std::vector<double> mean(static_cast<std::size_t>(channels), 0.0);
  for (std::int64_t frame = 0; frame < frames; ++frame) {
    bool triggered = false;
    std::int64_t flush = 0;
    for (std::int64_t c = 0; c < channels; ++c) {
      double& average = mean[static_cast<std::size_t>(c)];
      average = average * blend + at(frame, c) * (1.0 - blend);
      triggered = triggered || average >= options.trigger_level;
      if (!triggered) continue;
      // walk back through the recent frames to where the speech began; frames before the start count as silent
      std::int64_t last = p.history, quiet = p.history;
      for (std::int64_t back = 0; back < p.history; ++back) {
        const double value = back <= frame ? at(frame - back, c) : 0.0;
        if (value >= options.trigger_level && back <= last + p.gap) {
          quiet = last = back;
        } else if (value == 0.0 && last >= quiet) {
          quiet = back;
        }
      }
      flush = std::min(std::max(flush, std::min(p.history - 1, quiet)), p.history);
    }
    if (triggered) {
      const std::int64_t end = p.length + frame * p.period;
      const std::int64_t kept = p.lead + p.history * p.period + p.length;
      return from(std::max<std::int64_t>(end - kept + (p.history - flush) * p.period, 0));
    }
  }
  return from(samples);
}

}  // namespace pluss::ai::audible
