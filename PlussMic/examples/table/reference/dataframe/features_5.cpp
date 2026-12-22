#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    pluss::make_series({1, 2, 3})},
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi"})},
  }, pluss::make_note({"p1", "p2", "p3"}));
  DataFrame bad;
  try {
    auto sales_col = bad.features("sales");
  } catch (const pluss::Error& e) {
    std::cout << "features: " << e.message() << "\n";
  }
  return 0;
}
