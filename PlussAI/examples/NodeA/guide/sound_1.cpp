#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // Make a recording to work with: a 440 Hz note with a 50 Hz mains hum, in stereo at 16000 samples a second.
  const pluss::Series note = tone(440.0, 16000, 16000) + tone(50.0, 16000, 16000) * 0.6f;
  sonic::save("take.wav", note.reshape({1, 16000}).expand({2, 16000}), 16000);

  const sonic::Audio take = sonic::load("take.wav");
  const sonic::AudioInfo about = sonic::info("take.wav");

  std::cout << shape(take.waveform) << " " << take.waveform.dtype() << " at " << take.sample_rate << " Hz\n";
  std::cout << about.channels << " channels, " << about.samples << " samples, Float32 " << std::boolalpha << (about.encoding == sonic::Encoding::Float32) << "\n";
}
