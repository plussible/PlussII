#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"abc", "def"}))}, {"n", Stream(pluss::make_series({1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().findall("[0-9]+") << "\n";
  return 0;
}
