#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_note({"1", "2.5"}))},
  });
  std::cout << data.cast().series() << "\n";
  return 0;
}
