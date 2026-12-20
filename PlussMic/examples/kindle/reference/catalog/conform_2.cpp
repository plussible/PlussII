#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto other = Catalog({
      {"city", Stream(pluss::make_note({"a", "b", "c", "d"}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << people.conform(other) << "\n";
  return 0;
}
