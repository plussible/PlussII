#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"q", Stream(pluss::make_note({"b", "a", "b"}))},
  });
  std::cout << sales.factor("q", false, true) << "\n";
  return 0;
}
