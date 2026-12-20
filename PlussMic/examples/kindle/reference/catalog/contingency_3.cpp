#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1"}))},
  });
  std::cout << sales.contingency("region", "q") << "\n";
  return 0;
}
