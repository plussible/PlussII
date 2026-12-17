#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.view(0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "view: " << e.message() << "\n";
  }
  return 0;
}
