#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"4.0", "oops", "6.0"}));

  auto out = messy.cast().series();
  std::cout << out; std::cout << "\n";
  return 0;
}
