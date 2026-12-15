#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::SpeechFolderOptions o;
  std::cout << o.sample_rate << " Hz, samples " << o.samples << ", " << o.alphabet.classes() << " classes\n";
}
