#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::AudioFolderOptions o;
  std::cout << "rate " << o.sample_rate << ", samples " << o.samples << ", mono " << o.mono << ", transform " << static_cast<bool>(o.transform) << "\n";
}
