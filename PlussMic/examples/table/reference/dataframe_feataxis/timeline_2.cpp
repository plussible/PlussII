#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
       {"visit_date",  Shelf(pluss::make_timeline({
            "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}))}});
  DataFrame bad;
  try {
    auto out = bad.feataxis().timeline();
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
