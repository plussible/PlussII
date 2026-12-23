#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}));
  midterm = midterm.name("midterm");

  auto chart = midterm.plot().density();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
