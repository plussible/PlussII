#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto untitled = DataFrame({
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  }, Shelf(pluss::make_note({"Q1", "Q2", "Q3", "Q4"})));

  auto chart = untitled.plot().line("amount");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
