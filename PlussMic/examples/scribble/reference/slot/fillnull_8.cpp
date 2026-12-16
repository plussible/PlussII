#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto empty_cells = Slot::mix({pluss::series::null, pluss::series::null});
  std::cout << empty_cells.fillnull("none").tabelize().to_string() << "\n";
  return 0;
}
