#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",  Shelf(pluss::make_note({"Accra", "", "Tema"}),
                       pluss::make_series({true, false, true}, pluss::ScalarType::Bool))},
      {"score", Shelf(pluss::make_series({88.5, std::numeric_limits<double>::quiet_NaN(), 79.5}),
                       pluss::make_series({true, false, true}, pluss::ScalarType::Bool))},
  });
  DataFrame bad;
  try {
    bad.fillnull_("Unknown");
  } catch (const pluss::Error& e) {
    std::cout << "fillnull_: " << e.message() << "\n";
  }
  return 0;
}
