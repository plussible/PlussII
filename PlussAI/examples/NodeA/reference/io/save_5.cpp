#include <pluss/ai/sonic.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

int main() {
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f});
  const auto attempt = [](const std::string& path, const pluss::Series& x, std::int64_t rate, sonic::Encoding e) {
    try {
      sonic::save(path, x, rate, e);
    } catch (const pluss::Error& error) {
      std::cout << error.message() << "\n";
    }
  };
  using sonic::Encoding;
  attempt("a.wav", pluss::make_series({1, 2}), 8000, Encoding::Same);
  attempt("a.wav", wave.to(pluss::ScalarType::Int16), 8000, Encoding::Pcm24);
  attempt("a.wav", wave.reshape({1, 1, 2}), 8000, Encoding::Same);
  attempt("a.wav", wave, 0, Encoding::Same);
  attempt("a.wav", pluss::make_series({std::nanf(""), 0.5f}), 8000, Encoding::Pcm16);
  attempt("no/such/folder/a.wav", wave, 8000, Encoding::Same);
}
