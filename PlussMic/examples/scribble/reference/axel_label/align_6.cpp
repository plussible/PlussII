#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Slot;

int main() {
  const Axel data;
  try {
    std::cout << data.label().align(Slot(pluss::make_note({"mon"}))).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
