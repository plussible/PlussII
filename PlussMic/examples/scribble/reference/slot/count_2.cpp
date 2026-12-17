#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto flags = Slot(pluss::make_series({true, false, true}));
  std::cout << "true: " << flags.count().to_int() << "\n";
  std::cout << "false: " << flags.count(false).to_int() << "\n";
  return 0;
}
