#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto labeled = scores.label().set(Shelf(pluss::make_note({"Ada", "Bo", "Cy"})));

  auto values = labeled.label().values();
  std::cout << values; std::cout << "\n";

  std::cout << labeled.label().has();
  return 0;
}
