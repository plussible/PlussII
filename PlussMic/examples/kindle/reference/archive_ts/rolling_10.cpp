#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0}))}, {"city", Stream(pluss::make_note({"a", "b"}))}}),
  });
  std::cout << data.ts().rolling(2) << "\n";
  return 0;
}
