#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().kind(pluss::scribble::SlotKind::Series).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kind: " << e.message() << "\n";
  }
  return 0;
}
