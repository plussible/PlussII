#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"d", Stream(pluss::make_note({"2024-01-01"}))}});
  const auto when = data.cast().timeline();
  std::cout << when.cast().note() << "\n";
  return 0;
}
