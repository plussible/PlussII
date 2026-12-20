#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.keys({"city"}).nt().upper() << "\n";
  return 0;
}
