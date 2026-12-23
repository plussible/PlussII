#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto places = DataFrame({
      {"name", Shelf(pluss::make_note(
          {"accra central market", "east legon", "north kaneshie"}))},
  });
  std::cout << places; std::cout << "\n";

  auto out = places.nt().titlecase();
  std::cout << out; std::cout << "\n";
  return 0;
}
