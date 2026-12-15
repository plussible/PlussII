#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("half.wav", pluss::series::zeros({2, 4000}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)), 8000);

  const sonic::Audio audio = sonic::load("half.wav");

  std::cout << "channels " << audio.waveform.size(0) << "\n";
  std::cout << "samples " << audio.waveform.size(-1) << "\n";
  std::cout << "seconds " << static_cast<double>(audio.waveform.size(-1)) / audio.sample_rate << "\n";
}
