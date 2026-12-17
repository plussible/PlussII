#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const Slot& all) { return all.mul(2.0); };
  std::cout << data.transform(twice, pluss::table::ResultShape::Preserve) << "\n";
  return 0;
}
