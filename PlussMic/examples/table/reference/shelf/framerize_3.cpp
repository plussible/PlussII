#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto out = Shelf(pluss::make_series({7.0, 8.0})).framerize();
  std::cout << out << "\n";
  return 0;
}
