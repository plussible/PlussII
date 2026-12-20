#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Stream(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().length() << "\n";
  return 0;
}
