#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Slot;

int main() {
  const Axel data;
  try {
    std::cout << data.align_depth(Slot(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align_depth: " << e.message() << "\n";
  }
  return 0;
}
