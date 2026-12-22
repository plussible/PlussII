#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city", Shelf(pluss::make_note({"Tema", "Accra", "Tema", "Kumasi", ""}),
                      pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool))},
  });
  DataFrame bad;
  try {
    auto sorted_factor = bad.factor("city", false, /*sort_levels=*/true);
  } catch (const pluss::Error& e) {
    std::cout << "factor: " << e.message() << "\n";
  }
  return 0;
}
