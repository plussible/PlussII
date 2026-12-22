#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  try {
    std::cout << data.ts().rolling(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
