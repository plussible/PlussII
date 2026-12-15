#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.718281828459045, 10.0}));
  std::cout << data.log().tabelize().to_string() << "\n";
  return 0;
}
