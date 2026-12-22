#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto carried = data.kinds(pluss::scribble::Policy::series_only);
  std::cout << carried.kinds(std::nullopt).kinds().has_value() << "\n";
  return 0;
}
