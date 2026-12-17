#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const pluss::table::Shelf shelf;
  try {
    std::cout << Slot::from_shelf(shelf) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_shelf: " << e.message() << "\n";
  }
  return 0;
}
