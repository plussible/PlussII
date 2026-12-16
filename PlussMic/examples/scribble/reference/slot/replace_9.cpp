#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 1.0}));
  std::cout << data.replace(pluss::make_series(1.0), pluss::make_series(7.0)).tabelize().to_string() << "\n";
  std::cout << data.replace(pluss::make_series(1.0), pluss::series::null).tabelize().to_string() << "\n";
  std::cout << data.replace(pluss::series::null, pluss::make_series(7.0)).tabelize().to_string() << "\n";
  return 0;
}
