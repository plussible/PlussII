#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::Shelf;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().set(Shelf(pluss::make_note({"mon"}))).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
