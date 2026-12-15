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
  // Pitfall: a transcript with a character the alphabet lacks stops the folder from opening.
  make_speech();
  std::ofstream("speech/2.txt") << "go 2 the left\n";
  try {
    const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  const sonic::SpeechFolder folder("speech", {.sample_rate = 8000, .alphabet = sonic::Alphabet("abcdefghijklmnopqrstuvwxyz '2")});
  std::cout << folder.texts()[1] << ": read\n";
}
