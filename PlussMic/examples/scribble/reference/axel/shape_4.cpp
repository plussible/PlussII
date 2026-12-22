#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    const auto [depth, states, fields] = data.shape();
    std::cout << depth << " " << states << " " << fields << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
