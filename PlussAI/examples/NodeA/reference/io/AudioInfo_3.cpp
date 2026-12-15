#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::AudioInfo empty;
  std::cout << empty.sample_rate << " " << empty.channels << " " << empty.samples << " "
            << (empty.encoding == sonic::Encoding::Same) << "\n";
}
