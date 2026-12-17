#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.empty() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "empty: " << e.message() << "\n";
  }
  return 0;
}
