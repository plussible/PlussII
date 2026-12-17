#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.kindelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kindelize: " << e.message() << "\n";
  }
  return 0;
}
