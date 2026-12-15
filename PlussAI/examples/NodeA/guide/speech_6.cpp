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
  // Pitfall: the rate defaults to 16000. Features built for 8000 then read every pitch wrong.
  make_speech();
  for (const std::int64_t rate : {16000, 8000}) {
    const sonic::SpeechFolder folder("speech", rate == 16000 ? sonic::SpeechFolderOptions{} : sonic::SpeechFolderOptions{.sample_rate = rate});
    const pluss::Series clip = folder.get(0).at(0);
    const auto bin = sonic::spectrogram(clip, {.n_fft = 4096}).mean(-1).argmax().item<std::int64_t>();
    std::cout << clip.size(-1) << " samples; read as 8000 Hz the tone is " << bin * 8000.0 / 4096 << " Hz\n";
  }
}
