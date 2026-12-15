#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const pluss::Series wave = pluss::series::ones({5});
  const auto attempt = [](const pluss::Series& x, const sonic::FadeOptions& o) {
    try {
      sonic::fade(x, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, {.in_samples = 6});
  attempt(wave, {.out_samples = -1});
  attempt(wave.to(pluss::ScalarType::Int16), {});
}
