#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_json("missing.json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_json: " << e.message() << "\n";
  }
  return 0;
}
