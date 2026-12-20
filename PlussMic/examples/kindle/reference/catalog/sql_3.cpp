#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto prepared = data.sql().prepare("SELECT COUNT(*) AS n FROM df");
  std::cout << "prepared\n";
  return 0;
}
