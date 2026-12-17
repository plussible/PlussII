#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.cast().note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
