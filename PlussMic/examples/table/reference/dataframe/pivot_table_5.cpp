#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Tema"}))},
      {"channel", Shelf(pluss::make_note({"Card", "Cash", "Card", "Card", "Cash"}))},
      {"amount",  Shelf(pluss::make_series({20.0, 35.0, 10.0, 50.0, 40.0}))},
      {"status",  Shelf(pluss::make_note({"ok", "ok", "retry", "ok", "retry"}))},
  });

  DataFrame::PivotTableOptions mixed;
  mixed.index = {"city"};
  mixed.columns = {"channel"};
  mixed.specs = {
      {"amount_sum", "amount", DataFrame::GroupOp::Sum},
      {"status_mode", "status", DataFrame::GroupOp::Mode},
  };

  auto mixed_out = events.pivot_table(mixed);
  std::cout << mixed_out; std::cout << "\n";
  return 0;
}
