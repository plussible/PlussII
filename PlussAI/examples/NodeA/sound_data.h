// Made-up recordings for the audio examples, so that they run without downloading anything.
#pragma once

#include <pluss/ai/audible.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <string>

namespace sounds {

inline constexpr std::int64_t kRate = 8000;

// A tone of `seconds` with a little noise, [1, samples].
inline pluss::Series tone(double hertz, double seconds, std::uint64_t seed) {
  const auto samples = static_cast<std::int64_t>(seconds * kRate);
  const pluss::Series time =
      pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) /
      static_cast<float>(kRate);
  return ((time * (2.0 * std::numbers::pi * hertz)).sin() * 0.5 +
          pluss::series::randn({samples}, pluss::ScalarType::Float32, seed) * 0.02)
      .reshape({1, samples});
}

// Three kinds of sound in root/<kind>/<n>.wav: a steady tone, a rising sweep and noise.
inline void write_kinds(const std::string& root, int per_kind, std::uint64_t seed) {
  namespace fs = std::filesystem;
  namespace audible = pluss::ai::audible;
  const std::int64_t samples = kRate / 2;
  const pluss::Series time =
      pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) /
      static_cast<float>(kRate);
  for (const char* kind : {"hum", "noise", "sweep"}) fs::create_directories(fs::path(root) / kind);
  for (int i = 0; i < per_kind; ++i) {
    const std::string name = std::to_string(i) + ".wav";
    const std::uint64_t own = seed * 1000 + static_cast<std::uint64_t>(i);
    const double pitch = 200.0 + 25.0 * (i % 8);
    audible::save((fs::path(root) / "hum" / name).string(), tone(pitch, 0.5, own), kRate);
    audible::save((fs::path(root) / "noise" / name).string(),
                  pluss::series::randn({1, samples}, pluss::ScalarType::Float32, own + 1) * 0.2, kRate);
    const pluss::Series sweep = (time * (time * (2.0 * std::numbers::pi * 1200.0) + 2.0 * std::numbers::pi * pitch)).sin();
    audible::save((fs::path(root) / "sweep" / name).string(), (sweep * 0.5).reshape({1, samples}), kRate);
  }
}

// "Words" spelt with one tone per letter, root/<n>.wav with root/<n>.txt.
inline void write_words(const std::string& root, int count, std::uint64_t seed) {
  namespace fs = std::filesystem;
  fs::create_directories(root);
  const std::string letters = "abcd";
  const pluss::Series quiet =
      pluss::series::zeros({1, kRate / 20}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  std::uint64_t state = seed;
  const auto next = [&state](std::uint64_t below) {  // a small generator, so the words follow from the seed
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (state >> 33) % below;
  };
  for (int i = 0; i < count; ++i) {
    std::string word;
    pluss::Series clip = quiet;
    const auto length = 2 + next(3);
    for (std::uint64_t k = 0; k < length; ++k) {
      const auto which = next(letters.size());
      word += letters[which];
      clip = clip.unite({tone(400.0 * static_cast<double>(which + 1), 0.15, state), quiet}, 1, true);
    }
    pluss::ai::audible::save((fs::path(root) / (std::to_string(i) + ".wav")).string(), clip, kRate);
    std::ofstream((fs::path(root) / (std::to_string(i) + ".txt")).string()) << word << "\n";
  }
}

}  // namespace sounds
