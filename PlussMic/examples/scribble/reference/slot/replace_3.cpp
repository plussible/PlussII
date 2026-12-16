#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  std::cout << data.replace(pluss::series::null, 0.0).tabelize().to_string() << "\n";
  return 0;
}
