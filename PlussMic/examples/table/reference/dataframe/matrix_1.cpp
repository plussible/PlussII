#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto blocks = orders.matrix();
  std::cout << blocks.series_span().size() << "\n";
  std::cout << blocks.note_span().size() << "\n";
  std::cout << blocks.timeline_span().size() << "\n";
  std::cout << blocks.duration_span().size() << "\n";
  return 0;
}
