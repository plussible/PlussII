#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto plain = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out2 = plain.dropnull();
  std::cout << out2.size();
  return 0;
}
