#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.put(Slot(pluss::make_series({true})), 0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
  return 0;
}
