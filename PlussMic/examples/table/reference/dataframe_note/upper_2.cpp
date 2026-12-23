#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Accra", "tema", "Kumasi"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"gh-001", "Gh-002", "GH-003"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  DataFrame bad;
  try {
    auto out = bad.nt().upper();
  } catch (const pluss::Error& e) {
    std::cout << "upper: " << e.message() << "\n";
  }
  return 0;
}
