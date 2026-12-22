#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto validity = pluss::make_series({true, false, true}, pluss::ScalarType::Bool);
  auto cities = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "Kumasi"}), validity)},
  });

  auto filled = cities.fillnull("Unknown");
  std::cout << filled << "\n";
  return 0;
}
