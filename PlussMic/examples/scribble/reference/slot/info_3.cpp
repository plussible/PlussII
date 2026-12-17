#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    data.info();
  } catch (const pluss::Error& e) {
    std::cout << "info: " << e.message() << "\n";
  }
  return 0;
}
