#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto stmt = bad.sql().prepare("SELECT id, sales FROM df WHERE sales > {min_sales}");
  } catch (const pluss::Error& e) {
    std::cout << "prepare: " << e.message() << "\n";
  }
  return 0;
}
