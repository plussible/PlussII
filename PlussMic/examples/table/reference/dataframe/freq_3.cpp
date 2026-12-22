#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto keep_null = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema"}))},
      {"zone", Shelf(pluss::make_note({"West", "", "North"}),
                      pluss::make_series(std::vector<bool>{true, false, true}, pluss::ScalarType::Bool))},
  });

  auto out = keep_null.features({"city", "zone"}).freq({
      .dropnull = false,
      .sort = false,
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
