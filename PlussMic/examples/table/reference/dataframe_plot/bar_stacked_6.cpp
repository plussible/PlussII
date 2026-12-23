#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto breakdown = DataFrame({
      {"city",         Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"sales",        Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
      {"returns_cost", Shelf(pluss::make_series({15.0, 8.0, 20.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().bar_stacked("city", {"sales", "returns_cost"});
  } catch (const pluss::Error& e) {
    std::cout << "bar_stacked: " << e.message() << "\n";
  }
  return 0;
}
