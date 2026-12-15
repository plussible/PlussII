#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet("ab");
  const auto attempt = [&](const std::vector<std::int64_t>& classes) {
    try {
      alphabet.decode(classes);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({1, 3});
  attempt({-1});
}
