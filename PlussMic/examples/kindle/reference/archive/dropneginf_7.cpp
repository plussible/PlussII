#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, -std::numeric_limits<double>::infinity(), 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, -std::numeric_limits<double>::infinity()}))}}),
  });
  try {
    std::cout << data.dropneginf({"price"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropneginf: " << e.message() << "\n";
  }
  return 0;
}
