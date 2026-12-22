#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const Registry data;
  try {
    std::cout << data.insert(0, "x", Slot(pluss::make_series({0.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "insert: " << e.message() << "\n";
  }
  return 0;
}
