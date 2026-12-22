#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  Registry none;
  try {
    std::cout << none.align(Slot(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
