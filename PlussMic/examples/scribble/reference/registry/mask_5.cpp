#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.mask(Slot(pluss::make_series({true}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mask: " << e.message() << "\n";
  }
  return 0;
}
