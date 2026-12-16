#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  data.fillnull_(0.0);
  std::cout << data.tabelize().to_string() << "\n";
  return 0;
}
