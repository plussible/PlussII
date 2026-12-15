#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1234.5678, 2.5, 3.5}));
  std::cout << "to hundreds:\n" << data.round(-2).tabelize().to_string() << "\nwhole numbers:\n" << data.round().tabelize().to_string() << "\n";
  return 0;
}
