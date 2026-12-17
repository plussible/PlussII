#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << std::boolalpha << (data.stamp() == 0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stamp: " << e.message() << "\n";
  }
  return 0;
}
