#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.9, 2.1, -0.5}))},
  });
  const auto converted = data.astype(pluss::codem::ScalarType::Int64);
  std::cout << converted << "\n";
  return 0;
}
