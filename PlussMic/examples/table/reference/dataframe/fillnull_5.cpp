#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto validity = pluss::make_series({true, false, true}, pluss::ScalarType::Bool);
  auto cities = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "Kumasi"}), validity)},
  });
  DataFrame bad;
  try {
    auto filled = bad.fillnull("Unknown");
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
