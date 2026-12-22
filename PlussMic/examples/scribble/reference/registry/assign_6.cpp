#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.assign("x", Slot(pluss::make_series({1.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "assign: " << e.message() << "\n";
  }
  return 0;
}
