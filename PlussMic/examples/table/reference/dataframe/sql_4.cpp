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
    auto high_sales = bad.sql().execute("SELECT id, sales FROM df WHERE sales > 95");
  } catch (const pluss::Error& e) {
    std::cout << "sql: " << e.message() << "\n";
  }
  return 0;
}
