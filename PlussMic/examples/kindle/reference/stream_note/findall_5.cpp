#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.nt().findall("[0-9]+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "findall: " << e.message() << "\n";
  }
  return 0;
}
