#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.5, 2.0, 8.0}));
  const auto back = data.log().exp();
  std::cout << back.tabelize().to_string() << "\n";
  return 0;
}
