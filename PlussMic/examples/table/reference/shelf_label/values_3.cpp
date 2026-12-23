#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({150.0, 200.0, 100.0}));
  std::cout << sales.label().values();

  auto tagged = sales.label().set(Shelf(pluss::make_note({"c", "b", "a"})));
  std::cout << tagged.label().values();
  return 0;
}
