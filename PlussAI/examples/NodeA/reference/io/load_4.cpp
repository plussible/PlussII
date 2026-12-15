#include <pluss/ai/sonic.h>

#include <cstdint>
#include <fstream>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  sonic::save("ok.wav", pluss::make_series({0.0f, 0.5f}), 8000);
  std::ofstream("notes.wav") << "these are words, not sound";

  const auto attempt = [](const char* path, std::int64_t start, std::int64_t count) {
    try {
      sonic::load(path, true, start, count);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt("missing.wav", 0, -1);
  attempt("notes.wav", 0, -1);
  attempt("ok.wav", -1, -1);
  attempt("ok.wav", 0, -2);
}
