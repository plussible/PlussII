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

// Two recordings, each with what is said in it.
void make_speech() {
  std::filesystem::create_directories("speech");
  sonic::save("speech/1.wav", tone(300.0, 8000).reshape({1, 8000}), 8000);
  std::ofstream("speech/1.txt") << "go left\n";
  sonic::save("speech/2.wav", tone(500.0, 4800).reshape({1, 4800}), 8000);
  std::ofstream("speech/2.txt") << "stop\n";
}

int main() {
  // What a recogniser is given for training: clips, letters and both lengths.
  make_speech();
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  pluss::loader::DataLoader loader(folder, {.batch_size = 2});
  const sonic::Alphabet alphabet;

  for (const auto& batch : loader) {
    std::cout << "clips " << shape(batch.at(0)) << " letters " << shape(batch.at(1)) << "\n";
    for (std::int64_t i = 0; i < batch.at(0).size(0); ++i) {
      const auto count = batch.at(3).select(0, i).item<std::int64_t>();
      const auto letters = batch.at(1).select(0, i).slice(0, 0, count).items<std::int64_t>();
      std::cout << batch.at(2).select(0, i).item<std::int64_t>() << " samples say \"" << alphabet.decode(letters) << "\"\n";
    }
  }
}
