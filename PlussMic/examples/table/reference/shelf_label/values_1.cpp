#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0}));
  std::cout << sales.label().values();

  auto tagged = sales.label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  std::cout << tagged.label().values();
  return 0;
}
