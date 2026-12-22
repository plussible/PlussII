#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto visits = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "Accra", "Tema", ""}),
                     pluss::make_series(std::vector<bool>{true, false, true, true, false}))},
  });
  std::cout << visits.tally("city", 0, false);
  std::cout << visits.tally("city");
  return 0;
}
