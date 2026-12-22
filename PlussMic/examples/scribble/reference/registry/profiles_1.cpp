#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  for (const auto& [field, counts] : data.profiles()) {
    for (const auto& [kind, n] : counts) std::cout << field << " " << kind << " " << n << "\n";
  }
  return 0;
}
