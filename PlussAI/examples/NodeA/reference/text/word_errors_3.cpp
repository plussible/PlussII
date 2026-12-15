#include <pluss/ai/sonic.h>

#include <iostream>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const std::vector<std::string>& heard, const std::vector<std::string>& truth) {
    try {
      sonic::word_errors(heard, truth);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({"a"}, {});
  attempt({"a"}, {""});
}
