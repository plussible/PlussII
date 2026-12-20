#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto again = data.kindelize();
  std::cout << std::boolalpha << data.equals(again) << "\n";
  return 0;
}
