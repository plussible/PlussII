#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("tone.wav", pluss::series::zeros({2, 16000}, pluss::Config{}.with_dtype(pluss::ScalarType::Int16)), 8000);

  const sonic::AudioInfo info = sonic::info("tone.wav");

  std::cout << "rate " << info.sample_rate << "\n";
  std::cout << "channels " << info.channels << "\n";
  std::cout << "samples " << info.samples << "\n";
  std::cout << "seconds " << static_cast<double>(info.samples) / static_cast<double>(info.sample_rate) << "\n";
  std::cout << "16-bit " << (info.encoding == sonic::Encoding::Pcm16) << "\n";
}
