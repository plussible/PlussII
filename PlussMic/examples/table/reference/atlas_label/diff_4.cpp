#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::Shelf;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().diff(Shelf(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "diff: " << e.message() << "\n";
  }
  return 0;
}
