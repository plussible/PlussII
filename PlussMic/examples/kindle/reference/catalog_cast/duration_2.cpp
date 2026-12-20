#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"n", Stream(pluss::make_series({1.5, 2.0}))}});
  try {
    std::cout << data.cast().duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
