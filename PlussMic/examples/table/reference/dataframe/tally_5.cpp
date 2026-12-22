#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto visits = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "Accra", "Tema", ""}),
                     pluss::make_series(std::vector<bool>{true, false, true, true, false}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.tally("city", 0, false);
  } catch (const pluss::Error& e) {
    std::cout << "tally: " << e.message() << "\n";
  }
  return 0;
}
