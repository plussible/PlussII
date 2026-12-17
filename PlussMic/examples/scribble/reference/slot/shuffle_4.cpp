#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.shuffle(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
