#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = Catalog({{"score", Stream(pluss::make_series({3.0000001, 1.0, 4.0, 2.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  std::cout << std::boolalpha << data.equals(other) << " " << data.equals(other, 1e-3, 0.0) << "\n";
  return 0;
}
