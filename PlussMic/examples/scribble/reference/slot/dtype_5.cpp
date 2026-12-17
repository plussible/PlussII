#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.dtype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dtype: " << e.message() << "\n";
  }
  return 0;
}
