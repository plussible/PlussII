#include <pluss/ai/sonic.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const std::string& letters) {
    try {
      const sonic::Alphabet alphabet(letters);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt("");
  attempt("abca");
}
