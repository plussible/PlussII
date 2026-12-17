#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto top_two = [](const Slot& all) { return all.top(2); };
  std::cout << data.flow(top_two).mul(10.0) << "\n";
  return 0;
}
