#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "size: " << e.message() << "\n";
  }
  return 0;
}
