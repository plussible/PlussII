#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.as_duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_duration: " << e.message() << "\n";
  }
  return 0;
}
