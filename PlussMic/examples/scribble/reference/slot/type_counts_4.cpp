#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.type_counts().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "type_counts: " << e.message() << "\n";
  }
  return 0;
}
