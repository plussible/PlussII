#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Stream(pluss::make_series({4.0, 5.0, 6.0}))},
  });
  std::cout << data.transpose().transpose() << "\n";
  return 0;
}
