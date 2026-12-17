#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.as_note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_note: " << e.message() << "\n";
  }
  return 0;
}
