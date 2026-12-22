#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const Axel data;
  try {
    std::cout << data.map_registries([](const Registry& c) { return c; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_registries: " << e.message() << "\n";
  }
  return 0;
}
