#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}, {"b", Stream(pluss::make_series({3.0, 4.0}))}}),
  });
  try {
    std::cout << data.nkeys() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nkeys: " << e.message() << "\n";
  }
  return 0;
}
