#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"a", Catalog({{"x", Stream(pluss::make_series({1.0, 2.0}))}})},
      {"b", Catalog({{"y", Stream(pluss::make_series({1.0, 2.0}))}})},
  });
  std::cout << data.deduce().ncases() << "\n";
  return 0;
}
