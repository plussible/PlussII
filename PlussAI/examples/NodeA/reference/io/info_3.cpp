#include <pluss/ai/sonic.h>

#include <fstream>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::ofstream("broken.wav") << "RIFF";

  for (const char* path : {"missing.wav", "broken.wav"}) {
    try {
      sonic::info(path);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  }
}
