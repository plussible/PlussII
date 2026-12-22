#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    const auto archive = none.unsqueeze();
    std::cout << archive.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unsqueeze: " << e.message() << "\n";
  }
  return 0;
}
