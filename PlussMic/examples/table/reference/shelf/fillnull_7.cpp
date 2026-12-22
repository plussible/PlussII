#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    auto out2 = bad.fillnull("Unknown");
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
