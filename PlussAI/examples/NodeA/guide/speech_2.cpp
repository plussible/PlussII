#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Three recordings of a low hum and three of a high whistle, one folder each, of slightly different pitch.
void make_sounds() {
  for (const auto& [name, hertz] : {std::pair{"hum", 200.0}, std::pair{"whistle", 2500.0}}) {
    std::filesystem::create_directories(std::string("sounds/") + name);
    for (int i = 0; i < 3; ++i) {
      sonic::save(std::string("sounds/") + name + "/" + std::to_string(i) + ".wav",
                  tone(hertz * (1.0 + 0.03 * i), 4000).reshape({1, 4000}), 8000);
    }
  }
}

int main() {
  // Tell the classes apart: the average mel spectrum of each, then the nearest one for a new clip.
  make_sounds();
  const auto features = [](const pluss::Series& clip) {
    return sonic::to_db(sonic::mel_spectrogram(clip, 8000, {.n_fft = 256}, {.n_mels = 32})).mean(-1).flatten();
  };
  const sonic::AudioFolder folder("sounds", {.samples = 4000});
  std::vector<pluss::Series> sums(folder.classes().size());
  for (std::int64_t i = 0; i < folder.size(); ++i) {
    const auto sample = folder.get(i);
    const auto label = sample.at(1).items<std::int64_t>()[0];
    const pluss::Series f = features(sample.at(0));
    sums[label] = sums[label].defined() ? sums[label] + f : f;
  }

  for (const double hertz : {215.0, 2400.0}) {
    sonic::save("new.wav", tone(hertz, 6000).reshape({1, 6000}), 8000);
    const pluss::Series f = features(sonic::read_input("new.wav", {.sample_rate = 8000, .samples = 4000}));
    const float to_hum = (f - sums[0] / 3.0f).square().mean().item<float>();
    const float to_whistle = (f - sums[1] / 3.0f).square().mean().item<float>();
    std::cout << hertz << " Hz is a " << folder.classes()[to_hum < to_whistle ? 0 : 1] << "\n";
  }
}
