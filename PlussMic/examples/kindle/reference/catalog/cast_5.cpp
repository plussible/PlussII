#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_note({"1"}))},
      {"b", Stream(pluss::make_note({"2"}))},
  });
  std::cout << data.keys({"a"}).cast().series() << "\n";
  return 0;
}
