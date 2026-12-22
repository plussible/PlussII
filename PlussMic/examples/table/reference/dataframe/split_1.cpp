#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto panel = DataFrame(
      {
          {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "C"}))},
          {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Card", "Cash"}))},
          {"amount", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
          {"score", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      },
      Shelf(pluss::make_note({"r0", "r1", "r2", "r3", "r4"})));

  auto [lhs, rhs] = panel.split(0.4);
  std::cout << lhs; std::cout << "\n";
  std::cout << rhs; std::cout << "\n";
  return 0;
}
