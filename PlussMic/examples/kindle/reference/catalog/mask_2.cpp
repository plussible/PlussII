#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<std::string_view> chosen = {"score"};
  std::cout << data.mask(Stream(pluss::make_series({true, false, true, false})), chosen) << "\n";
  return 0;
}
