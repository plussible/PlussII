#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_note({"a", "b"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0}))},
      {"y", Stream(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.lengthen({"id"}, {"x"}, "var", "val") << "\n";
  return 0;
}
