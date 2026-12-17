#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.as_series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_series: " << e.message() << "\n";
  }
  return 0;
}
