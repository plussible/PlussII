#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({-1.5, "text", 2.5});
  const auto out = mixed.abs(pluss::scribble::Policy::series_only);
  std::cout << out.size() << " cells, number cells: " << out.slice(0, 1).value().to_dbl() << " and " << out.slice(2, 3).value().to_dbl() << ", text cell: " << out.slice(1, 2).value().to_str() << "\n";
  return 0;
}
