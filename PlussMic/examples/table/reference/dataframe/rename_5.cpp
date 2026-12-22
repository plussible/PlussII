#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"sales",    Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.rename("sales", "revenue");
  } catch (const pluss::Error& e) {
    std::cout << "rename: " << e.message() << "\n";
  }
  return 0;
}
