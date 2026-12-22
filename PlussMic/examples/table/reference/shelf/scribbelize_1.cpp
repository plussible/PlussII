#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = pluss::table::Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto out = shelf.scribbelize();
  std::cout << out << "\n";
  return 0;
}
