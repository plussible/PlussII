#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto first = data.fold([](const Slot& x) { return x.head(1); }, pluss::table::ResultShape::Reduce);
  std::cout << first << "\n";
  return 0;
}
