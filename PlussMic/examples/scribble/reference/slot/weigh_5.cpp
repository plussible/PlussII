#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.weigh({1.0, 1.0}, pluss::table::WindowStatistic::Mean, 1, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
