#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Slot;

int main() {
  const Axel data;
  try {
    std::cout << data.label().set(Slot(pluss::make_note({"mon"}))).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
