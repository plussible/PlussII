#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}), pluss::make_series({true, true, false}))}}),
  });
  try {
    std::cout << data.dropnull({"price"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
