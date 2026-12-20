#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto picked = none.keyaxis().timeline();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
