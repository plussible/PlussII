#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    const auto picked = none.fieldaxis().like("a");
  for (const auto& field : picked.tracks()) std::cout << field << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fieldaxis: " << e.message() << "\n";
  }
  return 0;
}
