#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.regify() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "regify: " << e.message() << "\n";
  }
  return 0;
}
