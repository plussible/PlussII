#pragma once

// Finding where speech starts (voice activity detection, after SoX).

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// Times are in seconds and frequencies in hertz. Raise `trigger_level` if noise is taken for speech.
struct VoiceOptions {
  double trigger_level = 7.0;
  double trigger_time = 0.25;
  double search_time = 1.0;      // how far back to look for quieter beginnings of the speech
  double allowed_gap = 0.25;     // silences this short do not end that search
  double lead_time = 0.0;        // extra audio to keep before the speech
  double boot_time = 0.35;       // the opening stretch used to learn the noise
  double noise_up_time = 0.1;
  double noise_down_time = 0.01;
  double noise_reduction = 1.35;
  double measure_rate = 20.0;    // measurements per second, each over two periods
  double smooth_time = 0.4;
  double highpass_hz = 50.0;     // the band that is looked at
  double lowpass_hz = 6000.0;
  double low_pitch_hz = 150.0;   // the range of voice pitch that counts
  double high_pitch_hz = 2000.0;
};

// [samples] or [channels, samples] with everything before the speech cut off; [..., 0] if none is found. Only the
// front is trimmed: for the end too, trim the time-reversed result and reverse it back.
::pluss::Series trim_silence(const ::pluss::Series& waveform, std::int64_t sample_rate, const VoiceOptions& options = {});

}  // namespace pluss::ai::audible
