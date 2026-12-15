#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("a.wav", pluss::series::zeros({1, 800}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)), 16000);

  const auto [sample_rate, channels, samples, encoding] = sonic::info("a.wav");

  std::cout << sample_rate << " " << channels << " " << samples << " "
            << (encoding == sonic::Encoding::Float32) << "\n";
}
