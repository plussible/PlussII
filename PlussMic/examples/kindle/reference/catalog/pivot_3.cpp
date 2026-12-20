#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1"}))},
      {"amt", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << sales.pivot("region", "q", "amt", false) << "\n";
  return 0;
}
