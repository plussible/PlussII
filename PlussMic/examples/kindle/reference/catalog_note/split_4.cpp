#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b;c", "d;e", "f"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().split("[-;]", {.regex = true, .prefix = "p"}) << "\n";
  return 0;
}
