#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"id", pluss::table::Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", pluss::table::Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.scribbelize();
  } catch (const pluss::Error& e) {
    std::cout << "scribbelize: " << e.message() << "\n";
  }
  return 0;
}
