#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.weigh({1.0, 3.0}, pluss::table::WindowStatistic::Mean, 2) << "\n";
  return 0;
}
