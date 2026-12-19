#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0}))},
  });
  try {
    std::cout << data.lor(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lor: " << e.message() << "\n";
  }
  return 0;
}
