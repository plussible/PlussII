#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto detailed = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"quarter", Shelf(pluss::make_note({"Q1", "Q1", "Q2", "Q1", "Q2"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 3.0, 4.0, 1.0, 5.0}))},
      {"revenue", Shelf(pluss::make_series({20.0, 30.0, 40.0, 10.0, 50.0}))},
  });

  DataFrame::PivotTableOptions options;
  options.index = {"city", "quarter"};
  options.columns = {"product"};
  options.values = {"units", "revenue"};
  options.aggfuncs = {DataFrame::GroupOp::Sum};
  options.index_separator = " / ";

  auto multi = detailed.pivot_table(options);
  std::cout << multi; std::cout << "\n";
  return 0;
}
