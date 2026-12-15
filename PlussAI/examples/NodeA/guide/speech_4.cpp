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
  // From a model's frame scores to text, and how wrong it is. Here the scores are written by hand: a path of
  // classes with blanks (0) between letters, with one letter of the first command wrong.
  make_speech();
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  const sonic::Alphabet alphabet;

  std::vector<std::string> heard;
  for (const std::string said : {"go lift", "stop"}) {
    std::vector<std::int64_t> path;
    for (const std::int64_t c : alphabet.encode(said)) path.insert(path.end(), {c, c, 0});
    const auto frames = static_cast<std::int64_t>(path.size());
    const auto classes = pluss::series::arange(0, alphabet.classes(), pluss::Config{}.with_dtype(pluss::ScalarType::Int64));
    const pluss::Series scores = pluss::make_series(path, {1, frames, 1}).eq(classes).to(pluss::ScalarType::Float32);
    heard.push_back(alphabet.decode(sonic::ctc_decode(scores)[0]));
  }

  for (std::size_t i = 0; i < heard.size(); ++i) std::cout << "heard \"" << heard[i] << "\", said \"" << folder.texts()[i] << "\"\n";
  std::cout << "characters wrong " << sonic::char_errors(heard, folder.texts()) << "\n";
  std::cout << "words wrong " << sonic::word_errors(heard, folder.texts()) << "\n";
}
