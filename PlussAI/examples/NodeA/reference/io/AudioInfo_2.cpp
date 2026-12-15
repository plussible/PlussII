#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Keep only the recordings a model can take as they are: mono, at 16000.
  const pluss::Series quiet = pluss::series::zeros({1, 100}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  sonic::save("mono16.wav", quiet, 16000);
  sonic::save("mono8.wav", quiet, 8000);
  sonic::save("stereo16.wav", pluss::series::zeros({2, 100}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)), 16000);

  for (const char* path : {"mono16.wav", "mono8.wav", "stereo16.wav"}) {
    const sonic::AudioInfo info = sonic::info(path);
    const bool ready = info.channels == 1 && info.sample_rate == 16000;
    std::cout << path << (ready ? " ready" : " needs converting") << "\n";
  }
}
