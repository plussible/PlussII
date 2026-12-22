#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"4", "oops", "6"}));

  auto out = messy.astype(pluss::codem::ScalarType::Int64);
  std::cout << out; std::cout << "\n";
  return 0;
}
