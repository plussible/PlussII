#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"n", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
