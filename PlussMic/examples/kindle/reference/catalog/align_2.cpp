#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data0 = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto data = data0.labels().set(pluss::make_note({"a", "b"}));
  std::cout << data.align(Stream(pluss::make_note({"b", "a", "c"})), 0.0) << "\n";
  return 0;
}
